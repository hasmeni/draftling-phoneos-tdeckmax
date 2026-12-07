#include "Memos.h"

#include <algorithm>

#include "SafePath.h"

namespace {

constexpr size_t kHeaderBytes = 44;
constexpr size_t kFlushBytes = 64 * 1024;    // about two seconds per write to the card
constexpr size_t kReadBytes = 16 * 1024;

void put32(std::string& s, size_t at, uint32_t v) {
  for (int i = 0; i < 4; ++i) s[at + i] = (char)((v >> (8 * i)) & 0xFF);
}
void put16(std::string& s, size_t at, uint16_t v) {
  s[at] = (char)(v & 0xFF);
  s[at + 1] = (char)(v >> 8);
}

// A PCM WAV header, mono, 16 bit, for `dataBytes` of samples.
std::string header(uint32_t rate, uint32_t dataBytes) {
  std::string h(kHeaderBytes, '\0');
  h.replace(0, 4, "RIFF");
  put32(h, 4, 36 + dataBytes);
  h.replace(8, 8, "WAVEfmt ");
  put32(h, 16, 16);          // size of the fmt chunk
  put16(h, 20, 1);           // PCM
  put16(h, 22, 1);           // mono
  put32(h, 24, rate);
  put32(h, 28, rate * 2);    // bytes per second
  put16(h, 32, 2);           // bytes per frame
  put16(h, 34, 16);          // bits per sample
  h.replace(36, 4, "data");
  put32(h, 40, dataBytes);
  return h;
}

}  // namespace

bool Memos::list(std::vector<MemoEntry>& out) {
  out.clear();
  if (!store_) return false;
  std::vector<FileEntry> files;
  if (!store_->list(kFolder, files)) {
    std::vector<FileEntry> root;
    return store_->list("/", root);   // no folder yet: no memos
  }
  for (const FileEntry& f : files) {
    if (f.isDir || !safepath::endsWith(f.name.c_str(), ".wav")) continue;
    MemoEntry e;
    e.name = f.name;
    e.seconds = f.size > kHeaderBytes ? (uint32_t)((f.size - kHeaderBytes) / (kRate * 2)) : 0;
    out.push_back(e);
  }
  std::sort(out.begin(), out.end(), [](const MemoEntry& a, const MemoEntry& b) { return a.name > b.name; });
  return true;
}

Memos::Result Memos::startRecording(const std::string& stem) {
  if (!available()) return Result::NoAudio;
  stop();
  std::vector<MemoEntry> existing;
  if (!list(existing)) return Result::NoCard;
  const int64_t free = store_->freeBytes();
  if (free >= 0 && free < kMinFreeBytes) return Result::CardFull;
  std::string name = stem + ".wav";
  for (int n = 2; n < 100; ++n) {
    bool taken = false;
    for (const MemoEntry& e : existing) taken = taken || safepath::sameFile(e.name.c_str(), name.c_str());
    if (!taken) break;
    name = stem + "-" + std::to_string(n) + ".wav";
  }
  const std::string path = std::string(kFolder) + "/" + name;
  if (!safepath::valid(path.c_str())) return Result::Failed;
  if (!store_->append(path, header(kRate, 0))) return Result::NoCard;
  if (!audio_->startRecording(kRate)) {
    store_->remove(path);
    return Result::NoAudio;
  }
  current_ = name;
  path_ = path;
  pending_.clear();
  dataBytes_ = 0;
  cutShort_ = false;
  state_ = State::Recording;
  return Result::Ok;
}

void Memos::flushRecording(bool all) {
  int16_t samples[1024];
  for (;;) {
    const size_t n = audio_->takeRecorded(samples, 1024);
    if (n == 0) break;
    pending_.append(reinterpret_cast<const char*>(samples), n * sizeof(int16_t));
    dataBytes_ += n * sizeof(int16_t);
  }
  if (pending_.empty() || (!all && pending_.size() < kFlushBytes)) return;
  if (!store_->append(path_, pending_)) {
    // The card failed or is full: what is on it stays, the rest of this recording is lost.
    cutShort_ = true;
    dataBytes_ -= pending_.size();
    pending_.clear();
    finishRecording();
    return;
  }
  pending_.clear();
}

void Memos::finishRecording() {
  if (state_ != State::Recording) return;
  state_ = State::Idle;
  audio_->stopRecording();
  int16_t samples[1024];
  while (size_t n = audio_->takeRecorded(samples, 1024)) {
    pending_.append(reinterpret_cast<const char*>(samples), n * sizeof(int16_t));
    dataBytes_ += n * sizeof(int16_t);
  }
  if (!pending_.empty() && !store_->append(path_, pending_)) {
    cutShort_ = true;
    dataBytes_ -= pending_.size();
  }
  pending_.clear();
  store_->writeAt(path_, 0, header(kRate, (uint32_t)dataBytes_));
  totalSamples_ = (uint32_t)(dataBytes_ / 2);
}

Memos::Result Memos::startPlayback(const std::string& name) {
  if (!available()) return Result::NoAudio;
  stop();
  const std::string path = std::string(kFolder) + "/" + name;
  const int64_t size = store_->fileSize(path);
  if (size <= (int64_t)kHeaderBytes) return Result::Failed;
  if (!audio_->startPlayback(kRate)) return Result::NoAudio;
  current_ = name;
  path_ = path;
  fileBytes_ = (uint64_t)size;
  readOffset_ = kHeaderBytes;
  playedSamples_ = 0;
  totalSamples_ = (uint32_t)((fileBytes_ - kHeaderBytes) / 2);
  pending_.clear();
  state_ = State::Playing;
  return Result::Ok;
}

void Memos::stop() {
  if (state_ == State::Recording) {
    finishRecording();
  } else if (state_ == State::Playing) {
    audio_->stopPlayback();
    state_ = State::Idle;
    pending_.clear();
  }
}

void Memos::poll() {
  if (state_ == State::Recording) {
    flushRecording(false);
    if (state_ == State::Recording && dataBytes_ / (kRate * 2) >= kMaxSeconds) finishRecording();
    return;
  }
  if (state_ != State::Playing) return;
  // Keep the speaker's queue full: read the next piece of the file while there is room for it.
  while (true) {
    if (pending_.size() < 2 && readOffset_ < fileBytes_) {
      std::string chunk;
      if (!store_->readAt(path_, readOffset_, chunk, kReadBytes) || chunk.empty()) {
        readOffset_ = fileBytes_;   // a card that fails ends the memo
      } else {
        readOffset_ += chunk.size();
        pending_ += chunk;
      }
    }
    const size_t samples = pending_.size() / 2;
    if (samples == 0) break;
    const size_t taken = audio_->queuePlayback(reinterpret_cast<const int16_t*>(pending_.data()), samples);
    playedSamples_ += taken;
    pending_.erase(0, taken * 2);
    if (taken < samples) break;   // the queue is full; the rest goes at the next pass
  }
  if (readOffset_ >= fileBytes_ && pending_.size() < 2 && audio_->playbackQueued() == 0) {
    audio_->stopPlayback();
    state_ = State::Idle;
  }
}

uint32_t Memos::elapsedSeconds() const {
  if (state_ == State::Recording) return (uint32_t)(dataBytes_ / (kRate * 2));
  if (state_ == State::Playing) {
    const size_t queued = audio_ ? audio_->playbackQueued() : 0;
    return (uint32_t)((playedSamples_ > queued ? playedSamples_ - queued : 0) / kRate);
  }
  return 0;
}
