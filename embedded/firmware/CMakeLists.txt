# Artemis Pico listener.
#
#   export PICO_SDK_PATH=/path/to/pico-sdk
#   cmake -S embedded/firmware -B embedded/firmware/build
#   cmake --build embedded/firmware/build -j
#
# Hold BOOTSEL, plug the Pico in, and copy build/artemis_pico.uf2 onto RPI-RP2.

cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(artemis_pico C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(artemis_pico
  src/main.cpp
  src/bus/i2c_bus.cpp
  src/bus/uart_rx.cpp
  src/devices/imu.cpp
  src/devices/ads1115.cpp
  src/devices/tfluna.cpp
  src/devices/ld19.cpp
  src/protocol/line.cpp
  src/protocol/snap.cpp
  src/pico_light.cpp
)

target_include_directories(artemis_pico PRIVATE src)
target_compile_options(artemis_pico PRIVATE -Wall -Wextra)

target_link_libraries(artemis_pico
  pico_stdlib
  hardware_i2c
  hardware_gpio
  hardware_uart
  hardware_irq
  hardware_watchdog
)

pico_enable_stdio_usb(artemis_pico 1)
pico_enable_stdio_uart(artemis_pico 0)

pico_add_extra_outputs(artemis_pico)
