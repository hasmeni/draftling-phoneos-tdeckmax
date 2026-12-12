#pragma once

// The AudioIo capability on the T-Deck MAX (Inkdeck): the ES8311 codec on I2S0 (MCLK 38, BCLK 39,
// LRCK 18, codec ASDOUT -> GPIO 17, GPIO 40 -> codec DSDIN, by the schematic's net names; LilyGO's
// TDeckMaxBoard.h names the two macros the other way round, which silenced the memos until 2026-12-12), the
// speaker behind the amplifier (expander leg 6) with the speaker switched to the codec (leg 10 low).
//
// A task on core 0 moves the samples between I2S and two rings in PSRAM, so the main loop can block for a panel
// refresh without losing sound: the recording ring holds 32 s at 16 kHz, the playback ring 8 s. Only the main
// loop touches the SD card (it shares the SPI bus with the panel) and the I2C bus (the codec's registers).

#include <Arduino.h>
#include <driver/i2s.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <atomic>
#include <cstdlib>

#include <board/Es8311.h>
#include <board/PinMap.h>
#include <board/Xl9555.h>
#include <hal/AudioIo.h>

class Esp32Audio : public AudioIo {
public:
  Esp32Audio(board::Es8311& codec, board::Xl9555& expander) : codec_(codec), expander_(expander) {}

  bool startRecording(uint32_t sampleRate) override {
    if (sampleRate != board::kCodecSampleRate || !ensureStarted()) return false;
    stopPlayback();
    recHead_ = recTail_ = 0;
    dropped_ = 0;
    i2s_zero_dma_buffer(I2S_NUM_0);
    i2s_start(I2S_NUM_0);
    if (!codec_.begin()) {
      i2s_stop(I2S_NUM_0);
      return false;
    }
    mode_ = Mode::Record;
    return true;
  }

  size_t takeRecorded(int16_t* out, size_t maxSamples) override {
    size_t n = 0;
    const size_t head = recHead_.load(std::memory_order_acquire);
    size_t tail = recTail_.load(std::memory_order_relaxed);
    while (n < maxSamples && tail != head) {
      out[n++] = rec_[tail];
      tail = (tail + 1) % kRecSamples;
    }
    recTail_.store(tail, std::memory_order_release);
    return n;
  }

  void stopRecording() override {
    if (mode_ != Mode::Record) return;
    mode_ = Mode::Idle;
    delay(30);   // the task finishes the block it reads
    i2s_stop(I2S_NUM_0);
    codec_.powerDown();
    level_ = 0;
  }

  uint32_t droppedSamples() const override { return dropped_; }

  bool startPlayback(uint32_t sampleRate) override {
    if (sampleRate != board::kCodecSampleRate || !ensureStarted()) return false;
    stopRecording();
    playHead_ = playTail_ = 0;
    i2s_zero_dma_buffer(I2S_NUM_0);
    i2s_start(I2S_NUM_0);
    if (!codec_.begin()) {
      i2s_stop(I2S_NUM_0);
      return false;
    }
    expander_.set(board::leg::kAudioSelect, false);   // the speaker hears the codec, not the modem
    expander_.set(board::leg::kAmplifier, true);
    mode_ = Mode::Play;
    return true;
  }

  size_t queuePlayback(const int16_t* samples, size_t count) override {
    size_t head = playHead_.load(std::memory_order_relaxed);
    const size_t tail = playTail_.load(std::memory_order_acquire);
    size_t n = 0;
    while (n < count && (head + 1) % kPlaySamples != tail) {
      play_[head] = samples[n++];
      head = (head + 1) % kPlaySamples;
    }
    playHead_.store(head, std::memory_order_release);
    return n;
  }

  size_t playbackQueued() const override {
    const size_t head = playHead_.load(), tail = playTail_.load();
    return (head + kPlaySamples - tail) % kPlaySamples;
  }

  void stopPlayback() override {
    if (mode_ != Mode::Play) return;
    mode_ = Mode::Idle;
    delay(30);
    expander_.set(board::leg::kAmplifier, false);
    i2s_stop(I2S_NUM_0);
    codec_.powerDown();
    level_ = 0;
  }

  int level() const override { return level_; }

private:
  enum class Mode : uint8_t { Idle, Record, Play };
  static constexpr size_t kRecSamples = 16000 * 32;   // 1 MB
  static constexpr size_t kPlaySamples = 16000 * 8;   // 256 KB
  static constexpr size_t kFrames = 256;              // stereo frames per I2S block (16 ms)

  bool ensureStarted() {
    if (started_) return true;
    rec_ = (int16_t*)heap_caps_malloc(kRecSamples * sizeof(int16_t), MALLOC_CAP_SPIRAM);
    play_ = (int16_t*)heap_caps_malloc(kPlaySamples * sizeof(int16_t), MALLOC_CAP_SPIRAM);
    if (!rec_ || !play_) return false;
    i2s_config_t cfg = {};
    cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX);
    cfg.sample_rate = board::kCodecSampleRate;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.intr_alloc_flags = 0;
    cfg.dma_buf_count = 8;
    cfg.dma_buf_len = kFrames;
    cfg.use_apll = false;
    cfg.tx_desc_auto_clear = true;
    cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;   // 4.096 MHz, what the codec's dividers expect
    if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) return false;
    i2s_pin_config_t pins = {};
    pins.mck_io_num = 38;
    pins.bck_io_num = 39;
    pins.ws_io_num = 18;
    // The schematic's net names, not LilyGO's macros, which name these two the other way round
    // (VOICE_MEMO_ANALYSIS_2026-12-12_1215.md). LilyGO's own examples send on 40 and listen on 17 too.
    pins.data_out_num = 40;   // to the codec's DSDIN: the speaker
    pins.data_in_num = 17;    // from the codec's ASDOUT: the microphone
    if (i2s_set_pin(I2S_NUM_0, &pins) != ESP_OK) return false;
    i2s_stop(I2S_NUM_0);
    xTaskCreatePinnedToCore(&Esp32Audio::taskEntry, "audio", 4096, this, 5, nullptr, 0);
    started_ = true;
    return true;
  }

  static void taskEntry(void* self) { static_cast<Esp32Audio*>(self)->run(); }

  void run() {
    int16_t block[kFrames * 2];
    for (;;) {
      size_t bytes = 0;
      if (mode_ == Mode::Record) {
        i2s_read(I2S_NUM_0, block, sizeof(block), &bytes, pdMS_TO_TICKS(100));
        const size_t frames = bytes / (2 * sizeof(int16_t));
        // The codec is mono; which slot carries it depends on its serial port setting, so the louder one is taken.
        long left = 0, right = 0;
        for (size_t i = 0; i < frames; ++i) {
          left += std::abs((int)block[2 * i]);
          right += std::abs((int)block[2 * i + 1]);
        }
        const int slot = right > left ? 1 : 0;
        int peak = 0;
        size_t head = recHead_.load(std::memory_order_relaxed);
        for (size_t i = 0; i < frames; ++i) {
          const int16_t s = block[2 * i + slot];
          peak = std::max(peak, std::abs((int)s));
          const size_t next = (head + 1) % kRecSamples;
          if (next == recTail_.load(std::memory_order_acquire)) {
            ++dropped_;
            continue;
          }
          rec_[head] = s;
          head = next;
        }
        recHead_.store(head, std::memory_order_release);
        level_ = peak * 100 / 32768;
      } else if (mode_ == Mode::Play) {
        size_t tail = playTail_.load(std::memory_order_relaxed);
        const size_t head = playHead_.load(std::memory_order_acquire);
        int peak = 0;
        for (size_t i = 0; i < kFrames; ++i) {
          int16_t s = 0;
          if (tail != head) {
            s = play_[tail];
            tail = (tail + 1) % kPlaySamples;
          }
          peak = std::max(peak, std::abs((int)s));
          block[2 * i] = block[2 * i + 1] = s;
        }
        playTail_.store(tail, std::memory_order_release);
        level_ = peak * 100 / 32768;
        i2s_write(I2S_NUM_0, block, sizeof(block), &bytes, pdMS_TO_TICKS(100));
      } else {
        vTaskDelay(pdMS_TO_TICKS(20));
      }
    }
  }

  board::Es8311& codec_;
  board::Xl9555& expander_;
  bool started_ = false;
  std::atomic<Mode> mode_{Mode::Idle};
  int16_t* rec_ = nullptr;
  int16_t* play_ = nullptr;
  std::atomic<size_t> recHead_{0}, recTail_{0}, playHead_{0}, playTail_{0};
  std::atomic<uint32_t> dropped_{0};
  std::atomic<int> level_{0};
};
