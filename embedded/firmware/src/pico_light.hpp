#pragma once

// Onboard LED. The Pico uses GP25. The pattern is an aircraft strobe:
// two short flashes, then a dark interval, once a second.
// init() starts a 10 ms timer so the pattern continues through bring-up sleeps.

namespace pico_light {

void init();

void update();

}  // namespace pico_light
