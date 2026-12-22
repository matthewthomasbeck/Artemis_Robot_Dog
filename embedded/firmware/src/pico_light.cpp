#include "pico_light.hpp"

#include "hardware/gpio.h"
#include "pico/time.h"

namespace pico_light {

namespace {

#ifdef PICO_DEFAULT_LED_PIN
constexpr unsigned kLedPin = PICO_DEFAULT_LED_PIN;
#else
constexpr unsigned kLedPin = 25;
#endif

// FAA 14 CFR 25.1401: 40 to 100 anticollision cycles per minute.
// 40 per minute is the slow end. The two pulses are long enough to read
// as flashes on the Pico LED; the regulation does not fix that width.
constexpr uint32_t kFlash1OnMs = 90;
constexpr uint32_t kFlashGapMs = 90;
constexpr uint32_t kFlash2OnMs = 90;
constexpr uint32_t kCycleMs = 1500;

repeating_timer_t g_timer{};
bool g_timer_on = false;

bool on_timer(repeating_timer_t*) {
    update();
    return true;
}

}  // namespace

void init() {
    gpio_init(kLedPin);
    gpio_set_dir(kLedPin, GPIO_OUT);
    gpio_put(kLedPin, false);
    update();
    if (!g_timer_on) {
        g_timer_on = add_repeating_timer_ms(10, on_timer, nullptr, &g_timer);
    }
}

void update() {
    const uint32_t t = to_ms_since_boot(get_absolute_time()) % kCycleMs;
    const bool on =
        t < kFlash1OnMs ||
        (t >= kFlash1OnMs + kFlashGapMs && t < kFlash1OnMs + kFlashGapMs + kFlash2OnMs);
    gpio_put(kLedPin, on);
}

}  // namespace pico_light
