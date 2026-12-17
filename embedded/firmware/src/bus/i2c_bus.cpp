#include "bus/i2c_bus.hpp"

#include "config.hpp"

#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "pico/stdlib.h"

namespace i2cbus {

namespace {

unsigned timeout_us(size_t len) {
    // ~9 bit-times per byte, twice, plus 25 ms. Giving up mid-byte is what
    // leaves a chip holding SDA, so only a device that is really gone hits this.
    const unsigned per_byte_us = (9u * 1000000u / cfg::i2c_baud_hz) * 2u + 1u;
    return 25000u + static_cast<unsigned>(len + 2) * per_byte_us;
}

void arm_pins() {
    gpio_set_function(cfg::i2c_sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(cfg::i2c_scl_pin, GPIO_FUNC_I2C);
    gpio_pull_up(cfg::i2c_sda_pin);
    gpio_pull_up(cfg::i2c_scl_pin);
}

}  // namespace

void init() {
    i2c_init(i2c0, cfg::i2c_baud_hz);
    arm_pins();
}

bool probe(uint8_t addr) {
    uint8_t dummy = 0;
    return i2c_read_timeout_us(i2c0, addr, &dummy, 1, false, timeout_us(1)) == 1;
}

bool write_reg8(uint8_t addr, uint8_t reg, uint8_t value) {
    const uint8_t buf[2] = {reg, value};
    return i2c_write_timeout_us(i2c0, addr, buf, 2, false, timeout_us(2)) == 2;
}

bool write_reg16_be(uint8_t addr, uint8_t reg, uint16_t value) {
    const uint8_t buf[3] = {
        reg,
        static_cast<uint8_t>(value >> 8),
        static_cast<uint8_t>(value & 0xFF),
    };
    return i2c_write_timeout_us(i2c0, addr, buf, 3, false, timeout_us(3)) == 3;
}

bool read_regs(uint8_t addr, uint8_t reg, uint8_t* out, size_t len) {
    if (i2c_write_timeout_us(i2c0, addr, &reg, 1, true, timeout_us(1)) != 1) {
        return false;
    }
    const int rc = i2c_read_timeout_us(i2c0, addr, out, len, false, timeout_us(len));
    return rc == static_cast<int>(len);
}

void recover() {
    i2c_deinit(i2c0);

    const unsigned sda = cfg::i2c_sda_pin;
    const unsigned scl = cfg::i2c_scl_pin;
    gpio_init(sda);
    gpio_init(scl);
    gpio_pull_up(sda);
    gpio_pull_up(scl);
    gpio_put(sda, false);
    gpio_put(scl, false);
    gpio_set_dir(sda, GPIO_IN);
    gpio_set_dir(scl, GPIO_IN);
    sleep_us(10);

    // Nine clocks let a chip finish the byte it was sending and release SDA.
    for (int i = 0; i < 9; ++i) {
        gpio_set_dir(scl, GPIO_OUT);
        sleep_us(5);
        gpio_set_dir(scl, GPIO_IN);
        sleep_us(5);
    }

    // STOP: SDA rises while SCL is high.
    gpio_set_dir(scl, GPIO_OUT);
    sleep_us(5);
    gpio_set_dir(sda, GPIO_OUT);
    sleep_us(5);
    gpio_set_dir(scl, GPIO_IN);
    sleep_us(5);
    gpio_set_dir(sda, GPIO_IN);
    sleep_us(10);

    init();
}

}  // namespace i2cbus
