#include "Es8311.h"

namespace board {

namespace {
// Registers, as Espressif's driver names them.
constexpr uint8_t kReset = 0x00;
constexpr uint8_t kClk01 = 0x01, kClk02 = 0x02, kClk03 = 0x03, kClk04 = 0x04, kClk05 = 0x05, kClk06 = 0x06,
                  kClk07 = 0x07, kClk08 = 0x08;
constexpr uint8_t kSdpIn = 0x09, kSdpOut = 0x0A;
constexpr uint8_t kSys0D = 0x0D, kSys0E = 0x0E, kSys12 = 0x12, kSys13 = 0x13, kSys14 = 0x14;
constexpr uint8_t kAdc16 = 0x16, kAdc17 = 0x17, kAdc1C = 0x1C;
constexpr uint8_t kDac32 = 0x32, kDac37 = 0x37;
}  // namespace

bool Es8311::begin() {
  if (!bus_.probe(kAddress)) return false;
  // Reset, then the power-on command.
  if (!write(kReset, 0x1F)) return false;
  delay_.delayMs(20);
  bool ok = write(kReset, 0x00) && write(kReset, 0x80);
  // Clocks: every clock on, MCLK from its pin.
  ok = ok && write(kClk01, 0x3F);
  uint8_t r = 0;
  ok = ok && read(kClk06, r) && write(kClk06, (uint8_t)(r & ~0x20));   // SCLK not inverted
  // 4.096 MHz MCLK, 16 kHz: pre-divider 1, multiplier 1x, ADC and DAC dividers 1, single speed, LRCK 256,
  // BCLK divider 4, oversampling 0x10.
  ok = ok && read(kClk02, r) && write(kClk02, (uint8_t)(r & 0x07));
  ok = ok && write(kClk03, 0x10) && write(kClk04, 0x10) && write(kClk05, 0x00);
  ok = ok && read(kClk06, r) && write(kClk06, (uint8_t)((r & 0xE0) | 0x03));
  ok = ok && read(kClk07, r) && write(kClk07, (uint8_t)(r & 0xC0));
  ok = ok && write(kClk08, 0xFF);
  // Serial port: slave, I2S, 16 bit in and out.
  ok = ok && read(kReset, r) && write(kReset, (uint8_t)(r & 0xBF));
  ok = ok && write(kSdpIn, 0x0C) && write(kSdpOut, 0x0C);
  // Analog power, PGA and ADC modulator, DAC, speaker driver, ADC DC offset removal, DAC equaliser bypass.
  ok = ok && write(kSys0D, 0x01) && write(kSys0E, 0x02) && write(kSys12, 0x00) && write(kSys13, 0x10);
  ok = ok && write(kAdc1C, 0x6A) && write(kDac37, 0x08);
  // Analog microphone, ADC volume.
  ok = ok && write(kAdc17, 0xC8) && write(kSys14, 0x1A);
  return ok && setMicGain(4) && setVolume(75);
}

bool Es8311::setMicGain(uint8_t step) { return write(kAdc16, step > 7 ? 7 : step); }

bool Es8311::setVolume(int percent) {
  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;
  return write(kDac32, (uint8_t)(percent == 0 ? 0 : percent * 256 / 100 - 1));
}

void Es8311::powerDown() {
  write(kDac32, 0x00);
  write(kAdc17, 0x00);
  write(kSys0E, 0xFF);
  write(kSys12, 0x02);
  write(kSys14, 0x00);
  write(kSys0D, 0xFC);
  write(kClk01, 0x00);
}

}  // namespace board
