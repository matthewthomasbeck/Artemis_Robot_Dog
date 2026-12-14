// Artemis Pico listener.
//
// The Pi sends a line and this board answers. While streaming, every 20 ms it
// writes one SNAP of the IMU, the four foot voltages, and the latest TF-Luna
// sample. LD19 bytes are not in that line; they are forwarded as LDP when the
// UART driver is ported. Device reads are still empty: SNAP carries zeros and
// dist_cm is -1 until those drivers fill Snap.
// The drivers live in bus/ and devices/. This loop does not call them yet.
// The MLX90640 is on the Pi, not on this board.
//
// SNAP <ms> <seq> <ax_g> <ay_g> <az_g> <gx_dps> <gy_dps> <gz_dps> <temp_c>
//      <v0> <v1> <v2> <v3> <mask> <dist_cm> <strength> <tfl_temp_c>

#include "config.hpp"

#include "hardware/watchdog.h"
#include "pico/stdlib.h"

#include <cstdio>
#include <cstring>

namespace {

struct Snap {
    float ax_g = 0;
    float ay_g = 0;
    float az_g = 0;
    float gx_dps = 0;
    float gy_dps = 0;
    float gz_dps = 0;
    float temp_c = 0;
    float volts[4] = {};
    int mask = 0;
    int dist_cm = -1;
    int strength = 0;
    float tfl_temp_c = 0;
};

Snap g_snap;
bool g_streaming = false;
uint32_t g_seq = 0;
uint32_t g_next_ms = 0;
char g_line[80];
unsigned g_len = 0;

void print_snap(uint32_t ms) {
    const Snap& s = g_snap;
    std::printf(
        "SNAP %lu %lu %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %d %d %d %.6f\n",
        static_cast<unsigned long>(ms),
        static_cast<unsigned long>(g_seq),
        static_cast<double>(s.ax_g),
        static_cast<double>(s.ay_g),
        static_cast<double>(s.az_g),
        static_cast<double>(s.gx_dps),
        static_cast<double>(s.gy_dps),
        static_cast<double>(s.gz_dps),
        static_cast<double>(s.temp_c),
        static_cast<double>(s.volts[0]),
        static_cast<double>(s.volts[1]),
        static_cast<double>(s.volts[2]),
        static_cast<double>(s.volts[3]),
        s.mask,
        s.dist_cm,
        s.strength,
        static_cast<double>(s.tfl_temp_c));
    g_seq += 1;
}

void print_status() {
    std::printf("STATUS imu=ABSENT ads1115=ABSENT tfluna=ABSENT ld19=ABSENT\n");
}

void handle_line() {
    if (std::strcmp(g_line, "PING") == 0) {
        std::printf("PONG %s\n", cfg::version);
    } else if (std::strcmp(g_line, "STATUS") == 0) {
        print_status();
    } else if (std::strcmp(g_line, "STREAM 1") == 0) {
        g_streaming = true;
        g_next_ms = to_ms_since_boot(get_absolute_time());
        std::printf("STREAM on\n");
    } else if (std::strcmp(g_line, "STREAM 0") == 0) {
        g_streaming = false;
        std::printf("STREAM off\n");
    }
}

void take_byte(int ch) {
    if (ch == '\n' || ch == '\r') {
        if (g_len == 0) {
            return;
        }
        g_line[g_len] = '\0';
        handle_line();
        g_len = 0;
        return;
    }
    if (ch < 32 || ch > 126) {
        g_len = 0;
        return;
    }
    if (g_len + 1 >= sizeof(g_line)) {
        g_len = 0;
        return;
    }
    g_line[g_len++] = static_cast<char>(ch);
}

}  // namespace

int main() {
    stdio_init_all();
    watchdog_enable(cfg::watchdog_ms, true);
    std::printf("artemis pico %s\n", cfg::version);

    while (true) {
        watchdog_update();
        int ch = getchar_timeout_us(0);
        if (ch != PICO_ERROR_TIMEOUT) {
            take_byte(ch);
        }
        const uint32_t now = to_ms_since_boot(get_absolute_time());
        if (g_streaming && static_cast<int32_t>(now - g_next_ms) >= 0) {
            print_snap(now);
            g_next_ms = now + cfg::snap_period_ms;
        }
    }
}
