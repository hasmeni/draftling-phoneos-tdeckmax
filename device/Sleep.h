#pragma once

// Light sleep for the time the power logic allows. The processor wakes on the timer, on a key or touch
// (their interrupt lines change), and on the modem's ring line (an incoming call or text). **Nothing sleeps
// while a cable is attached**: the USB bridge of the ESP32-S3 is switched off in light sleep and the console
// disappears; that rule is the power policy's (docs/core/power-policy.md), this function only carries a decision out.
//
// A line wakes on a level, not an edge (that is what light sleep offers), and a line that already has the level
// ends the sleep at once: in the night of 2026-10-14 the keyboard's interrupt and the ring line read low before
// every one of 398,000 sleeps, and none lasted. So each line is armed with the level it does not have now: a
// line that idles high wakes on low, one that idles low wakes on high, whatever its polarity (decision D-34).

#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#include <board/LoopStats.h>
#include <board/PinMap.h>

// What one sleep reports for the loop line (decision D-33): the wake lines that were low before it, which end a
// sleep at once, and what ended it.
struct SleepReport {
  uint8_t lowBefore = 0;   // board::LoopStats::lineBit(...) of every wake line that read low
  board::LoopStats::WakeCause cause = board::LoopStats::WakeCause::Other;
};

inline SleepReport lightSleep(uint32_t milliseconds) {
  using board::LoopStats;
  SleepReport report;
  const struct { uint8_t pin; LoopStats::WakeLine line; } lines[] = {
      {board::pin::kKeyboardInterrupt, LoopStats::WakeLine::Keyboard},
      {board::pin::kTouchInterrupt, LoopStats::WakeLine::Touch},
      {board::pin::kModemRing, LoopStats::WakeLine::Ring},
  };
  for (const auto& l : lines) {
    const bool low = digitalRead(l.pin) == LOW;
    if (low) report.lowBefore |= LoopStats::lineBit(l.line);
    gpio_wakeup_enable((gpio_num_t)l.pin, low ? GPIO_INTR_HIGH_LEVEL : GPIO_INTR_LOW_LEVEL);
  }
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup((uint64_t)milliseconds * 1000ULL);
  Serial.flush();
  esp_light_sleep_start();
  switch (esp_sleep_get_wakeup_cause()) {
    case ESP_SLEEP_WAKEUP_TIMER: report.cause = LoopStats::WakeCause::Timer; break;
    case ESP_SLEEP_WAKEUP_GPIO: report.cause = LoopStats::WakeCause::Line; break;
    default: report.cause = LoopStats::WakeCause::Other; break;
  }
  return report;
}

// Draftling variant: the person's switch-off. The battery stays connected (MCore MAX's way on this board): Phone
// OS's switch-off disconnects it in the charger, and on the owner's unit only a USB cable connected it again
// (2026-12-06). The processor sleeps deep until a key of the keyboard is pressed (its interrupt line, GPIO 15,
// an RTC pin, goes low) or the switch on the case resets the board through the charger; either starts the
// firmware from the top. `keysQuiet` empties the keyboard's queue and says whether its line is high again, so
// that the key that confirmed the switch-off, still held or just released, does not wake the device at once.
[[noreturn]] inline void deepSleepUntilKey(bool (*keysQuiet)()) {
  for (int i = 0; i < 40 && !keysQuiet(); ++i) delay(50);   // up to 2 s for the last key to be let go
  const gpio_num_t key = (gpio_num_t)board::pin::kKeyboardInterrupt;
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);   // keeps the pull-up of the line in deep sleep
  rtc_gpio_pullup_en(key);
  rtc_gpio_pulldown_dis(key);
  esp_sleep_enable_ext1_wakeup(1ULL << key, ESP_EXT1_WAKEUP_ANY_LOW);   // one pin: any low is this one low
  Serial.flush();
  esp_deep_sleep_start();
}
