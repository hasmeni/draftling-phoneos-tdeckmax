#pragma once

// Draftling variant: the motion sensor hub of the public release build (`pio run -e release`, DRAFTLING_NO_MOTION).
// The real hub (device/Esp32Bhi260Hub.h) loads Bosch's BHI260AP firmware image into the chip, and that image's
// redistribution terms are not verified (THIRD_PARTY.md), so a binary that is handed out must not contain it.
// This hub never starts: the device has no motion sensor and no Motion tile, and nothing of Bosch's image is
// compiled. The writer, the reader and everything else do not use the sensor.

#include <board/AccelerometerHub.h>

class NoMotionHub : public board::AccelerometerHub {
public:
  bool start() override { return false; }
  void stop() override {}
  bool read(float& x, float& y, float& z) override {
    x = y = z = 0.0f;
    return false;
  }
};
