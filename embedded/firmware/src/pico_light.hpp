#pragma once

// Onboard LED. The Pico uses GP25. The pattern is an aircraft strobe:
// two flashes, then a dark interval, at 40 cycles per minute.
// init() starts a 10 ms timer so the pattern continues through bring-up sleeps.

namespace pico_light {

void init();

void update();

}  // namespace pico_light
