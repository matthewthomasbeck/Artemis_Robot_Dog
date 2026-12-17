#include "devices/tfluna.hpp"

#include "bus/uart_rx.hpp"
#include "config.hpp"

#include "hardware/watchdog.h"
#include "pico/stdlib.h"

#include <cstdio>

namespace tfluna {

namespace {

constexpr int frame_bytes = 9;
constexpr uint8_t header = 0x59;
constexpr int uart_index = 1;
constexpr int wait_ms = 1000;
constexpr int frames_needed = 3;

uartrx::Ring g_rx;
uint8_t g_buf[frame_bytes];
int g_idx = 0;
uint32_t g_ok = 0;
uint32_t g_bad = 0;

void fail(DevStatus& status, DevState state, const char* detail) {
    status.state = state;
    std::snprintf(status.detail, sizeof(status.detail), "%s", detail);
}

}  // namespace

bool poll(Sample& out) {
    uint8_t byte = 0;
    while (uartrx::pop(g_rx, byte)) {
        if (g_idx < 2) {
            // Two 0x59 bytes in a row start a frame.
            if (byte == header) {
                g_buf[g_idx++] = byte;
            } else {
                g_idx = 0;
            }
            continue;
        }
        g_buf[g_idx++] = byte;
        if (g_idx < frame_bytes) {
            continue;
        }
        g_idx = 0;

        uint8_t sum = 0;
        for (int i = 0; i < frame_bytes - 1; ++i) {
            sum = static_cast<uint8_t>(sum + g_buf[i]);
        }
        if (sum != g_buf[frame_bytes - 1]) {
            ++g_bad;
            continue;
        }
        ++g_ok;
        out.dist_cm = g_buf[2] | (g_buf[3] << 8);
        out.strength = g_buf[4] | (g_buf[5] << 8);
        const int temp_raw = g_buf[6] | (g_buf[7] << 8);
        out.temp_c = temp_raw / 8.0f - 256.0f;
        return true;
    }
    return false;
}

bool init(DevStatus& status) {
    g_idx = 0;
    g_ok = 0;
    g_bad = 0;
    status.addr = 0;
    status.detail[0] = '\0';

    uartrx::start(g_rx, uart_index, cfg::tfluna_tx_pin, cfg::tfluna_rx_pin, cfg::tfluna_baud);

    Sample sample;
    const absolute_time_t deadline = make_timeout_time_ms(wait_ms);
    while (!time_reached(deadline) && g_ok < frames_needed) {
        watchdog_update();
        if (!poll(sample)) {
            sleep_ms(5);
        }
    }

    if (g_ok >= frames_needed) {
        status.state = DevState::Ok;
        std::snprintf(
            status.detail,
            sizeof(status.detail),
            "dist=%dcm strength=%d",
            sample.dist_cm,
            sample.strength);
        return true;
    }

    const uint32_t bytes = g_rx.total_bytes;
    if (bytes == 0 && g_rx.overflows == 0) {
        char detail[64];
        std::snprintf(detail, sizeof(detail), "no bytes on GP%u", cfg::tfluna_rx_pin);
        fail(status, DevState::NotFound, detail);
        return false;
    }
    char detail[64];
    std::snprintf(
        detail,
        sizeof(detail),
        "%lu bytes but %lu good frames",
        static_cast<unsigned long>(bytes),
        static_cast<unsigned long>(g_ok));
    fail(status, DevState::Error, detail);
    return false;
}

}  // namespace tfluna
