#include "devices/ld19.hpp"

#include "bus/uart_rx.hpp"
#include "config.hpp"

#include "hardware/watchdog.h"
#include "pico/stdlib.h"

#include <cstdio>
#include <cstring>

namespace ld19 {

namespace {

constexpr uint8_t header = 0x54;
constexpr uint8_t verlen = 0x2C;
constexpr int uart_index = 0;
constexpr int wait_ms = 2500;  // the motor needs time to spin up
constexpr int packets_needed = 5;

uartrx::Ring g_rx;
uint8_t g_buf[raw_bytes];
int g_idx = 0;
uint32_t g_ok = 0;
uint32_t g_bad = 0;
uint16_t g_speed_dps = 0;

// CRC-8, poly 0x4D, init 0. Same bit order as the LD19 datasheet.
uint8_t crc8(const uint8_t* bytes, int len) {
    uint8_t crc = 0;
    for (int i = 0; i < len; ++i) {
        crc ^= bytes[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x4D)
                               : static_cast<uint8_t>(crc << 1);
        }
    }
    return crc;
}

void fail(DevStatus& status, DevState state, const char* detail) {
    status.state = state;
    std::snprintf(status.detail, sizeof(status.detail), "%s", detail);
}

}  // namespace

bool poll(Packet& out) {
    uint8_t byte = 0;
    while (uartrx::pop(g_rx, byte)) {
        if (g_idx == 0) {
            if (byte == header) {
                g_buf[g_idx++] = byte;
            }
            continue;
        }
        if (g_idx == 1) {
            if (byte == verlen) {
                g_buf[g_idx++] = byte;
            } else {
                g_idx = byte == header ? 1 : 0;
                if (g_idx == 1) {
                    g_buf[0] = header;
                }
            }
            continue;
        }
        g_buf[g_idx++] = byte;
        if (g_idx < raw_bytes) {
            continue;
        }
        g_idx = 0;
        if (crc8(g_buf, raw_bytes - 1) != g_buf[raw_bytes - 1]) {
            ++g_bad;
            continue;
        }
        ++g_ok;
        g_speed_dps = static_cast<uint16_t>(g_buf[2] | (g_buf[3] << 8));
        std::memcpy(out.raw, g_buf, raw_bytes);
        out.valid = true;
        return true;
    }
    return false;
}

bool init(DevStatus& status) {
    g_idx = 0;
    g_ok = 0;
    g_bad = 0;
    g_speed_dps = 0;
    status.addr = 0;
    status.detail[0] = '\0';

    uartrx::start(g_rx, uart_index, cfg::ld19_tx_pin, cfg::ld19_rx_pin, cfg::ld19_baud);

    const absolute_time_t deadline = make_timeout_time_ms(wait_ms);
    while (!time_reached(deadline) && g_ok < packets_needed) {
        watchdog_update();
        Packet packet;
        if (!poll(packet)) {
            sleep_ms(5);
        }
    }

    if (g_ok >= packets_needed) {
        status.state = DevState::Ok;
        std::snprintf(
            status.detail,
            sizeof(status.detail),
            "%.1fHz scan, %lu pkts",
            g_speed_dps / 360.0f,
            static_cast<unsigned long>(g_ok));
        return true;
    }

    const uint32_t bytes = g_rx.total_bytes;
    if (bytes == 0 && g_rx.overflows == 0) {
        char detail[64];
        std::snprintf(detail, sizeof(detail), "no bytes on GP%u", cfg::ld19_rx_pin);
        fail(status, DevState::NotFound, detail);
        return false;
    }
    char detail[64];
    std::snprintf(
        detail,
        sizeof(detail),
        "%lu bytes, %lu good / %lu bad",
        static_cast<unsigned long>(bytes),
        static_cast<unsigned long>(g_ok),
        static_cast<unsigned long>(g_bad));
    fail(status, DevState::Error, detail);
    return false;
}

}  // namespace ld19
