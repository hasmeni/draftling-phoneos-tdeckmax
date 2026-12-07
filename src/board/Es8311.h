#pragma once

// The ES8311 audio codec at 0x18 (Draftling variant): the microphone's ADC and the speaker's DAC of the T-Deck
// MAX, on I2S with MCLK from the processor (GPIO 38, 256 x the sample rate). This class only sets the codec's
// registers over I2C; the samples go over I2S (device/Esp32Audio.h).
//
// The register values follow Espressif's ES8311 driver (esp-bsp, components/es8311, Apache-2.0, see
// THIRD_PARTY.md): the reset and power-up order, the clock dividers for 4.096 MHz MCLK at 16 kHz, 16-bit I2S in
// slave mode, the analog microphone with its PGA, and the DAC to the speaker driver. Written anew for this tree.

#include <cstdint>

#include "Delay.h"
#include "I2cBus.h"

namespace board {

constexpr uint32_t kCodecSampleRate = 16000;

class Es8311 {
public:
  Es8311(I2cBus& bus, Delay& delay) : bus_(bus), delay_(delay) {}

  // Resets the codec and sets it up for 16 kHz, 16 bit, ADC and DAC on. MCLK must already run. False when the
  // codec does not answer.
  bool begin();
  // Microphone gain in steps of 6 dB, 0 (0 dB) to 7 (42 dB).
  bool setMicGain(uint8_t step);
  // Speaker volume, 0 to 100.
  bool setVolume(int percent);
  // Analog parts and clocks off; begin() starts it again.
  void powerDown();

  static constexpr uint8_t kAddress = 0x18;

private:
  bool write(uint8_t reg, uint8_t value) { return bus_.writeRegister(kAddress, reg, value); }
  bool read(uint8_t reg, uint8_t& value) { return bus_.readRegister(kAddress, reg, value); }

  I2cBus& bus_;
  Delay& delay_;
};

}  // namespace board
