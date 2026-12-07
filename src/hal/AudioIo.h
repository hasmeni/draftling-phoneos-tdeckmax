#pragma once

// Capability (Draftling variant): the microphone and the speaker, as streams of 16-bit mono samples. The device
// implements it with the ES8311 codec over I2S (device/Esp32Audio.h); a background task keeps the samples moving
// while the main loop is busy (a refresh of the panel takes up to three seconds), so recording and playback only
// need to be fed or emptied once per pass of the loop. Recording and playback do not run at the same time.

#include <cstddef>
#include <cstdint>

class AudioIo {
public:
  virtual ~AudioIo() = default;

  // Starts the microphone. False when the codec does not answer.
  virtual bool startRecording(uint32_t sampleRate) = 0;
  // Moves up to `maxSamples` recorded samples to `out`; the number moved.
  virtual size_t takeRecorded(int16_t* out, size_t maxSamples) = 0;
  virtual void stopRecording() = 0;
  // Samples lost because the loop did not take them in time (since startRecording).
  virtual uint32_t droppedSamples() const = 0;

  // Starts the speaker (codec output, amplifier on). False when the codec does not answer.
  virtual bool startPlayback(uint32_t sampleRate) = 0;
  // Queues up to `count` samples; the number taken (0 when the queue is full).
  virtual size_t queuePlayback(const int16_t* samples, size_t count) = 0;
  // Samples queued and not yet played.
  virtual size_t playbackQueued() const = 0;
  virtual void stopPlayback() = 0;

  // The loudest sample of the last tenth of a second, 0 to 100, for a level meter.
  virtual int level() const = 0;
};
