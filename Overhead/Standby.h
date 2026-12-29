#pragma once
#include "Config.h"
#include <driver/gpio.h>
#include <driver/usb_serial_jtag.h>
#include <esp_sleep.h>

namespace scope {
// M5Dial v1.1 FT3267 interrupt and front button, both active low.
// M5GFX and M5Unified already set these up as inputs. Leave touch powered.
constexpr gpio_num_t TOUCH_IRQ = GPIO_NUM_14, FRONT_KEY = GPIO_NUM_42;

// Called only after the user's finger lifts and the network task parks.
// With a Mac attached the USB clock needs to keep running for uploads.
// When light sleep isn't possible, controls() continues to poll the Dial.
inline bool sleepUntilInput() {
  if (!LIGHT_SLEEP || (KEEP_USB_ONLINE && usb_serial_jtag_is_connected())) return false;
  if (!gpio_get_level(FRONT_KEY) || (TAP_TO_WAKE && !gpio_get_level(TOUCH_IRQ))) return false;
  bool button = gpio_wakeup_enable(FRONT_KEY, GPIO_INTR_LOW_LEVEL) == ESP_OK;
  bool touch = TAP_TO_WAKE && gpio_wakeup_enable(TOUCH_IRQ, GPIO_INTR_LOW_LEVEL) == ESP_OK;
  bool armed = button && (!TAP_TO_WAKE || touch) && esp_sleep_enable_gpio_wakeup() == ESP_OK;
  bool wake = false;
  if (armed) {
    // A periodic failsafe checks the input pins again. It never lights the LCD.
    if (esp_sleep_enable_timer_wakeup(30ULL * 1000000) == ESP_OK) {
      wake = esp_light_sleep_start() == ESP_OK && esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO;
      esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
    }
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
  }
  if (touch) gpio_wakeup_disable(TOUCH_IRQ);
  if (button) gpio_wakeup_disable(FRONT_KEY);
  return wake;
}
} // namespace scope
