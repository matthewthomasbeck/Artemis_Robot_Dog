#pragma once

// Artemis Pico 1.0 pin map, from electrical/components.
// The MLX90640 is on the Pi I2C header, not on this board.
// Both lidars talk and this board only listens.

#include <cstdint>

namespace cfg {

constexpr unsigned i2c_sda_pin = 4;  // physical 6, I2C0, MPU6050 and ADS1115
constexpr unsigned i2c_scl_pin = 5;  // physical 7
constexpr unsigned i2c_baud_hz = 100 * 1000;
constexpr uint8_t imu_addr = 0x68;
// ADDR is tied to GND, which is 0x48. On the Pi this same strap has also
// answered as SCL (0x4B). 0x49 is ADDR to VDD and 0x4A is ADDR to SDA.
constexpr uint8_t ads_addr = 0x48;
constexpr uint8_t ads_addrs[] = {ads_addr, 0x4B, 0x49, 0x4A};

constexpr int ld19_tx_pin = -1;
constexpr unsigned ld19_rx_pin = 1;  // physical 2, UART0
constexpr unsigned ld19_baud = 230400;

constexpr int tfluna_tx_pin = -1;
constexpr unsigned tfluna_rx_pin = 9;  // physical 12, UART1
constexpr unsigned tfluna_baud = 115200;

constexpr unsigned snap_period_ms = 10;  // 100 Hz SNAP clock until the Pi sends RATE
constexpr unsigned watchdog_ms = 500;
constexpr char version[] = "0.1.0";

// MPU6050 full-scale. The contract uses these same ranges.
constexpr int accel_range_g = 8;
constexpr int gyro_range_dps = 1000;

// ADS1115 single-shot, +/-4.096 V, 128 SPS. Four channels share that rate.
constexpr int ads_pga_mv = 4096;
constexpr int ads_sps = 128;

}  // namespace cfg
