#include "bus/i2c_bus.hpp"

namespace i2cbus {

void init() {}

bool probe(uint8_t) { return false; }

bool write_reg8(uint8_t, uint8_t, uint8_t) { return false; }

bool read_regs(uint8_t, uint8_t, uint8_t*, size_t) { return false; }

void recover() {}

}  // namespace i2cbus
