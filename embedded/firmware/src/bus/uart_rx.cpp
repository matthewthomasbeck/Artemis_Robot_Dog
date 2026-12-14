#include "bus/uart_rx.hpp"

namespace uartrx {

void start(Ring&, int, int, unsigned, unsigned) {}

bool pop(Ring&, uint8_t&) { return false; }

}  // namespace uartrx
