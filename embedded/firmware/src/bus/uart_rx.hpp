#pragma once

#include <cstdint>

// IRQ ring for a receive-only UART. The hardware FIFO is 32 bytes.
// LD19 is UART0, GP1, 230400. TF-Luna is UART1, GP9, 115200.
// tx_pin < 0 leaves the transmitter unconfigured.

namespace uartrx {

struct Ring {
    static constexpr uint32_t size = 4096;  // power of two
    int uart_index = 0;
    volatile uint32_t head = 0;  // written by the IRQ
    volatile uint32_t tail = 0;  // written by the reader
    volatile uint32_t overflows = 0;
    volatile uint32_t total_bytes = 0;
    uint8_t buf[size]{};
};

void start(Ring& ring, int uart_index, int tx_pin, unsigned rx_pin, unsigned baud);

bool pop(Ring& ring, uint8_t& out);

}  // namespace uartrx
