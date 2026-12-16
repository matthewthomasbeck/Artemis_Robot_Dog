#include "devices/imu.hpp"

#include "bus/i2c_bus.hpp"
#include "config.hpp"

#include "hardware/watchdog.h"
#include "pico/stdlib.h"

#include <cmath>
#include <cstdio>

namespace imu {

namespace {

constexpr uint8_t reg_smplrt_div = 0x19;
constexpr uint8_t reg_config = 0x1A;
constexpr uint8_t reg_gyro_config = 0x1B;
constexpr uint8_t reg_accel_config = 0x1C;
constexpr uint8_t reg_accel_xout_h = 0x3B;
constexpr uint8_t reg_pwr_mgmt_1 = 0x6B;
constexpr uint8_t reg_who_am_i = 0x75;

// AFS_SEL = 2 and FS_SEL = 2. LSB counts are the datasheet values for those ranges.
constexpr uint8_t accel_config_byte = 0x10;
constexpr uint8_t gyro_config_byte = 0x10;
constexpr float accel_lsb_per_g = 4096.0f;
constexpr float gyro_lsb_per_dps = 32.8f;

constexpr uint8_t addrs[] = {cfg::imu_addr, 0x69};

static_assert(cfg::accel_range_g == 8, "accel_config_byte is the ±8 g range");
static_assert(cfg::gyro_range_dps == 1000, "gyro_config_byte is the ±1000 dps range");

uint8_t g_addr = 0;

bool who_am_i_ok(uint8_t id) {
    // A genuine MPU6050 returns 0x68. GY-521 clones commonly return the others.
    return id == 0x68 || id == 0x70 || id == 0x72 || id == 0x98;
}

bool fail(DevStatus& status, DevState state, const char* detail) {
    status.state = state;
    std::snprintf(status.detail, sizeof(status.detail), "%s", detail);
    return false;
}

}  // namespace

bool init(DevStatus& status) {
    g_addr = 0;
    status.addr = 0;
    status.detail[0] = '\0';

    for (uint8_t addr : addrs) {
        if (i2cbus::probe(addr)) {
            g_addr = addr;
            break;
        }
    }
    if (g_addr == 0) {
        return fail(status, DevState::NotFound, "no ACK at 0x68/0x69");
    }
    status.addr = g_addr;

    uint8_t id = 0;
    if (!i2cbus::read_regs(g_addr, reg_who_am_i, &id, 1)) {
        return fail(status, DevState::Error, "WHO_AM_I read failed");
    }
    if (!who_am_i_ok(id)) {
        char detail[64];
        std::snprintf(detail, sizeof(detail), "unexpected WHO_AM_I=0x%02X", id);
        return fail(status, DevState::Error, detail);
    }

    // Wake from sleep, then let the clock settle before configuring.
    if (!i2cbus::write_reg8(g_addr, reg_pwr_mgmt_1, 0x00)) {
        return fail(status, DevState::Error, "wake write failed");
    }
    watchdog_update();
    sleep_ms(100);

    const bool configured =
        i2cbus::write_reg8(g_addr, reg_config, 0x03) &&             // DLPF 44 Hz
        i2cbus::write_reg8(g_addr, reg_smplrt_div, 0x09) &&         // 1 kHz / 10 = 100 Hz
        i2cbus::write_reg8(g_addr, reg_gyro_config, gyro_config_byte) &&
        i2cbus::write_reg8(g_addr, reg_accel_config, accel_config_byte);
    if (!configured) {
        return fail(status, DevState::Error, "config write failed");
    }
    watchdog_update();
    sleep_ms(20);

    Sample sample;
    if (!read(sample)) {
        return fail(status, DevState::Error, "first sample read failed");
    }

    // At rest the accelerometer should see about 1 g in total.
    const float magnitude = std::sqrt(
        sample.ax_g * sample.ax_g + sample.ay_g * sample.ay_g + sample.az_g * sample.az_g);
    if (magnitude < 0.5f || magnitude > 1.5f) {
        char detail[64];
        std::snprintf(detail, sizeof(detail), "WHO=0x%02X but |a|=%.2fg (expect ~1)", id, magnitude);
        return fail(status, DevState::Error, detail);
    }

    status.state = DevState::Ok;
    std::snprintf(
        status.detail,
        sizeof(status.detail),
        "WHO=0x%02X |a|=%.2fg %.1fC",
        id,
        magnitude,
        sample.temp_c);
    return true;
}

bool read(Sample& out) {
    if (g_addr == 0) {
        return false;
    }
    uint8_t bytes[14];
    if (!i2cbus::read_regs(g_addr, reg_accel_xout_h, bytes, sizeof(bytes))) {
        return false;
    }
    auto be16 = [&](int index) {
        return static_cast<int16_t>((bytes[index] << 8) | bytes[index + 1]);
    };

    out.ax_g = be16(0) / accel_lsb_per_g;
    out.ay_g = be16(2) / accel_lsb_per_g;
    out.az_g = be16(4) / accel_lsb_per_g;
    out.temp_c = be16(6) / 340.0f + 36.53f;
    out.gx_dps = be16(8) / gyro_lsb_per_dps;
    out.gy_dps = be16(10) / gyro_lsb_per_dps;
    out.gz_dps = be16(12) / gyro_lsb_per_dps;
    return true;
}

}  // namespace imu
