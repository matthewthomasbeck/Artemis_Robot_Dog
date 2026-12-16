#pragma once

#include <cstddef>
#include <cstdint>

// I2C0 on GP4/GP5, 100 kHz. MPU6050 at 0x68 and ADS1115 at 0x48.
// A transfer that runs past its timeout returns false. recover() runs after
// repeated failures: nine SCL pulses, a STOP, then the controller is reset.

namespace i2cbus {

void init();

bool probe(uint8_t addr);

bool write_reg8(uint8_t addr, uint8_t reg, uint8_t value);

// ADS1115 config and conversion registers are 16-bit big-endian.
bool write_reg16_be(uint8_t addr, uint8_t reg, uint16_t value);

bool read_regs(uint8_t addr, uint8_t reg, uint8_t* out, size_t len);

void recover();

}  // namespace i2cbus
