#include "devices/ads1115.hpp"

#include "bus/i2c_bus.hpp"
#include "config.hpp"

#include "hardware/watchdog.h"
#include "pico/stdlib.h"

#include <cstdio>

namespace ads1115 {

namespace {

constexpr uint8_t reg_conversion = 0x00;
constexpr uint8_t reg_config = 0x01;
constexpr uint16_t os_start = 0x8000;
// Single-shot, ±4.096 V, 128 SPS, comparator off. MUX is ORed in per channel.
constexpr uint16_t config_base = 0x0383;
constexpr uint16_t mux_ain[channel_count] = {0x4000, 0x5000, 0x6000, 0x7000};
constexpr float volts_per_bit = (cfg::ads_pga_mv / 1000.0f) / 32768.0f;
constexpr int conv_timeout_ms = 25;
// 128 SPS finishes in about 7.8 ms. OS still reads as idle until the new
// conversion actually starts, so a read sooner than this would publish the
// previous result again.
constexpr int conv_min_us = 6000;
constexpr int hunt_gap_ms = 250;
constexpr int miss_limit = 3;
constexpr int recover_gap_us = 250000;

static_assert(cfg::ads_pga_mv == 4096, "config_base PGA bits are ±4.096 V");
static_assert(cfg::ads_sps == 128, "config_base data-rate bits are 128 SPS");

uint8_t g_addr = 0;
int g_channel = 0;
bool g_converting = false;
absolute_time_t g_started{};
absolute_time_t g_deadline{};
absolute_time_t g_next_hunt{};
float g_volts[channel_count]{};
int g_pending = 0;
int g_misses = 0;
uint32_t g_last_recover_us = 0;

uint32_t now_ms() {
    return to_ms_since_boot(get_absolute_time());
}

bool read_reg16(uint8_t reg, uint16_t& out) {
    uint8_t bytes[2] = {};
    if (g_addr == 0 || !i2cbus::read_regs(g_addr, reg, bytes, 2)) {
        return false;
    }
    out = static_cast<uint16_t>((bytes[0] << 8) | bytes[1]);
    return true;
}

void log_move(uint8_t previous, uint8_t now) {
    if (previous == 0) {
        std::printf("LOG %lu ads1115 back at 0x%02X\n", static_cast<unsigned long>(now_ms()), now);
        return;
    }
    std::printf(
        "LOG %lu ads1115 0x%02X -> 0x%02X\n",
        static_cast<unsigned long>(now_ms()),
        previous,
        now);
}

void log_lost() {
    std::printf("LOG %lu ads1115 lost\n", static_cast<unsigned long>(now_ms()));
}

// Last address first, then the other straps. A probe of the address we already
// hold is the fast path. Nothing in 0x48-0x4B is the IMU.
bool scan(bool log_changes) {
    const uint8_t previous = g_addr;
    if (previous != 0 && i2cbus::probe(previous)) {
        return true;
    }
    for (uint8_t addr : cfg::ads_addrs) {
        watchdog_update();
        if (addr == previous || !i2cbus::probe(addr)) {
            continue;
        }
        g_addr = addr;
        if (log_changes) {
            log_move(previous, addr);
        }
        return true;
    }
    if (log_changes && previous != 0) {
        log_lost();
    }
    g_addr = 0;
    return false;
}

bool find_addr(bool log_changes) {
    if (scan(log_changes)) {
        g_misses = 0;
        return true;
    }
    g_next_hunt = make_timeout_time_ms(hunt_gap_ms);
    if (++g_misses < miss_limit) {
        return false;
    }
    const uint32_t now = time_us_32();
    if (static_cast<int32_t>(now - g_last_recover_us) < recover_gap_us) {
        return false;
    }
    g_misses = 0;
    g_last_recover_us = now;
    // No address answered. A stuck SDA line looks the same as a missing chip,
    // so unstick the bus once and look again. An address move does not get here:
    // scan() finds the new strap on the first pass.
    i2cbus::recover();
    std::printf("LOG %lu ads1115 i2c recover\n", static_cast<unsigned long>(now_ms()));
    return scan(log_changes);
}

bool chip_present() {
    if (g_addr != 0) {
        return true;
    }
    if (!time_reached(g_next_hunt)) {
        return false;
    }
    g_next_hunt = make_timeout_time_ms(hunt_gap_ms);
    return find_addr(true);
}

void note_fail() {
    g_converting = false;
    find_addr(true);
}

bool start_channel(int channel) {
    const uint16_t word = static_cast<uint16_t>(config_base | mux_ain[channel] | os_start);
    return i2cbus::write_reg16_be(g_addr, reg_config, word);
}

bool conversion_done(bool& io_ok) {
    uint16_t status = 0;
    if (!read_reg16(reg_config, status)) {
        io_ok = false;
        return false;
    }
    io_ok = true;
    return (status & os_start) != 0;
}

bool claim(uint8_t addr) {
    const uint16_t probe_cfg = static_cast<uint16_t>(config_base | mux_ain[0]);
    g_addr = addr;
    if (!i2cbus::write_reg16_be(addr, reg_config, probe_cfg)) {
        return false;
    }
    uint16_t readback = 0;
    if (!read_reg16(reg_config, readback)) {
        return false;
    }
    // OS reads as 1 while idle. The other bits are the config we wrote.
    return (readback & 0x7FFF) == (probe_cfg & 0x7FFF);
}

void publish(Sample& out) {
    for (int i = 0; i < channel_count; ++i) {
        out.volts[i] = g_volts[i];
    }
    out.mask = g_pending;
    g_pending = 0;
}

}  // namespace

bool init(DevStatus& status) {
    g_addr = 0;
    g_channel = 0;
    g_converting = false;
    g_pending = 0;
    g_misses = 0;
    g_next_hunt = {};
    for (int i = 0; i < channel_count; ++i) {
        g_volts[i] = 0;
    }

    bool saw_ack = false;
    for (uint8_t addr : cfg::ads_addrs) {
        watchdog_update();
        if (!i2cbus::probe(addr)) {
            continue;
        }
        saw_ack = true;
        if (!claim(addr)) {
            continue;
        }
        status.addr = g_addr;
        status.state = DevState::Ok;
        std::snprintf(status.detail, sizeof(status.detail), "addr 0x%02X", g_addr);
        return true;
    }

    g_addr = 0;
    status.addr = 0;
    status.state = saw_ack ? DevState::Error : DevState::NotFound;
    std::snprintf(
        status.detail,
        sizeof(status.detail),
        saw_ack ? "config readback failed" : "no ADS1115 at 0x48-0x4B");
    return false;
}

bool read(Sample& out) {
    if (!chip_present()) {
        return false;
    }
    if (!g_converting) {
        if (!start_channel(g_channel)) {
            note_fail();
            return false;
        }
        g_converting = true;
        g_started = get_absolute_time();
        g_deadline = make_timeout_time_ms(conv_timeout_ms);
        return false;
    }
    if (absolute_time_diff_us(g_started, get_absolute_time()) < conv_min_us) {
        return false;
    }

    bool io_ok = false;
    const bool done = conversion_done(io_ok);
    if (!io_ok) {
        note_fail();
        return false;
    }
    if (!done) {
        if (time_reached(g_deadline)) {
            note_fail();
        }
        return false;
    }

    uint16_t raw = 0;
    if (!read_reg16(reg_conversion, raw)) {
        note_fail();
        return false;
    }
    g_volts[g_channel] = static_cast<int16_t>(raw) * volts_per_bit;
    g_pending |= 1 << g_channel;
    g_channel = (g_channel + 1) % channel_count;
    g_misses = 0;
    g_converting = false;
    publish(out);

    if (start_channel(g_channel)) {
        g_converting = true;
        g_started = get_absolute_time();
        g_deadline = make_timeout_time_ms(conv_timeout_ms);
    } else {
        note_fail();
    }
    return true;
}

}  // namespace ads1115
