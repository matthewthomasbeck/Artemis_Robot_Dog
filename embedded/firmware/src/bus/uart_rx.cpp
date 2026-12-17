#include "bus/uart_rx.hpp"

#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/sync.h"
#include "hardware/uart.h"

namespace uartrx {

namespace {

Ring* g_rings[NUM_UARTS] = {};
bool g_handler_installed[NUM_UARTS] = {};

void drain(unsigned index) {
    Ring* ring = g_rings[index];
    uart_inst_t* uart = UART_INSTANCE(index);
    while (uart_is_readable(uart)) {
        const uint8_t byte = static_cast<uint8_t>(uart_get_hw(uart)->dr & 0xFF);
        if (ring == nullptr) {
            continue;
        }
        const uint32_t next = (ring->head + 1) & (Ring::size - 1);
        if (next == ring->tail) {
            ++ring->overflows;
            continue;
        }
        ring->buf[ring->head] = byte;
        __dmb();
        ring->head = next;
        ++ring->total_bytes;
    }
}

void on_uart0() { drain(0); }
void on_uart1() { drain(1); }

}  // namespace

void start(Ring& ring, int uart_index, int tx_pin, unsigned rx_pin, unsigned baud) {
    const unsigned index = static_cast<unsigned>(uart_index);
    const unsigned irq = index == 0 ? UART0_IRQ : UART1_IRQ;
    uart_inst_t* uart = UART_INSTANCE(index);

    irq_set_enabled(irq, false);

    ring.uart_index = uart_index;
    ring.head = 0;
    ring.tail = 0;
    ring.overflows = 0;
    ring.total_bytes = 0;
    g_rings[index] = &ring;

    uart_init(uart, baud);
    uart_set_format(uart, 8, 1, UART_PARITY_NONE);
    uart_set_hw_flow(uart, false, false);
    uart_set_fifo_enabled(uart, true);

    if (tx_pin >= 0) {
        gpio_set_function(static_cast<unsigned>(tx_pin), GPIO_FUNC_UART);
    }
    gpio_set_function(rx_pin, GPIO_FUNC_UART);
    gpio_pull_up(rx_pin);

    // INIT calls start again. The exclusive handler can only be installed once.
    if (!g_handler_installed[index]) {
        irq_set_exclusive_handler(irq, index == 0 ? on_uart0 : on_uart1);
        g_handler_installed[index] = true;
    }
    uart_set_irqs_enabled(uart, true, false);
    irq_set_enabled(irq, true);
}

bool pop(Ring& ring, uint8_t& out) {
    if (ring.tail == ring.head) {
        return false;
    }
    out = ring.buf[ring.tail];
    __dmb();
    ring.tail = (ring.tail + 1) & (Ring::size - 1);
    return true;
}

}  // namespace uartrx
