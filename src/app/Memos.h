#pragma once

// Voice memos (Draftling variant): recordings of the microphone as WAV files in /memos on the SD card, 16 kHz,
// 16 bit, mono (32 KB a second, about 1.9 MB a minute). PCM WAV, so any computer plays them and no codec licence
// is involved.
//
// Recording appends to the file in pieces of about two seconds and writes the header's sizes at the end; a memo
// whose recording was cut by a power loss keeps the sound written so far, with sizes of zero in its header (most
// players still play it). A recording stops by itself at kMaxSeconds, or when the card has less than 1 MB free.
//
// The host calls poll() every pass of the loop while recording or playing.

#include <cstdint>
#include <string>
#include <vector>

#include "../hal/AudioIo.h"
#include "../hal/ConfigStore.h"

struct MemoEntry {
  std::string name;
  uint32_t seconds = 0;
};

class Memos {
public:
  static constexpr const char* kFolder = "/memos";
  static constexpr uint32_t kRate = 16000;
  static constexpr uint32_t kMaxSeconds = 30 * 60;
  static constexpr int64_t kMinFreeBytes = 1024 * 1024;

  enum class State : uint8_t { Idle, Recording, Playing };
  enum class Result : uint8_t { Ok, NoAudio, NoCard, CardFull, Failed };

  void attach(AudioIo* audio, ConfigStore* store) {
    audio_ = audio;
    store_ = store;
  }
  bool available() const { return audio_ != nullptr && store_ != nullptr; }

  // The memos on the card, newest first (the names sort by time). False when the card cannot be read.
  bool list(std::vector<MemoEntry>& out);

  // `stem` is the name without its ending ("memo-20261206-1530"); a number is added when it is taken.
  Result startRecording(const std::string& stem);
  Result startPlayback(const std::string& name);
  // Ends what runs; a recording is completed (its header written).
  void stop();
  void poll();

  State state() const { return state_; }
  // The memo being recorded or played.
  const std::string& current() const { return current_; }
  uint32_t elapsedSeconds() const;
  uint32_t totalSeconds() const { return totalSamples_ / kRate; }
  int level() const { return audio_ ? audio_->level() : 0; }
  // The last recording ended because the card failed or ran full.
  bool cutShort() const { return cutShort_; }

private:
  void flushRecording(bool all);
  void finishRecording();

  AudioIo* audio_ = nullptr;
  ConfigStore* store_ = nullptr;
  State state_ = State::Idle;
  std::string current_;
  std::string path_;
  std::string pending_;          // recorded bytes not yet on the card
  uint64_t dataBytes_ = 0;       // samples on the card or pending, in bytes
  uint64_t readOffset_ = 0;      // playback: the next byte of the file
  uint64_t fileBytes_ = 0;
  uint64_t playedSamples_ = 0;
  uint32_t totalSamples_ = 0;
  bool cutShort_ = false;
};
