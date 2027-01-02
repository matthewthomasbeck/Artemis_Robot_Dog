# firmware

This folder is the Raspberry Pi Pico image. The Pico listens to the TF-Luna, the ADS1115 with its four foot sensors, the MPU6050, and the LD19. It packs each round of samples into one `SNAP` line and forwards each LD19 packet as its own `LDP` line. The MLX90640 is on the Pi, not on this board. The Pico does not speak ROS. `pico_link` in `../onboard` is the ROS node on the other end of USB serial.

The Artemis Pico is running this image. `STATUS` reports `imu`, `ads1115`, `tfluna`, and `ld19`. `STREAM ON` prints `SNAP` and `LDP` lines.

## layout

`src/main.cpp` is the boot and the run loop. `src/config.hpp` is the pin map, the sensor addresses, and version `0.1.0`.

- `src/bus/i2c_bus.cpp` is I2C0 on GP4 and GP5, 100 kHz, for the IMU and the ADS1115.
- `src/bus/uart_rx.cpp` is the two receive-only UARTs: UART0 GP1 at 230400 for the LD19, UART1 GP9 at 115200 for the TF-Luna.
- `src/devices/` holds one driver per sensor.
- `src/protocol/line.cpp` parses the lines the Pi sends and formats `STATUS` and `RATE`.
- `src/protocol/snap.cpp` formats `SNAP` and `LDP`.
- `src/pico_light.cpp` drives the onboard LED on GP25.

## build

The SDK on the Artemis Pi is `~/pico-sdk`. From that Pi:

```bash
export PICO_SDK_PATH=$HOME/pico-sdk
cmake -S ~/Projects/Artemis/embedded/firmware -B ~/Projects/Artemis/embedded/firmware/build
cmake --build ~/Projects/Artemis/embedded/firmware/build -j
ls -l ~/Projects/Artemis/embedded/firmware/build/artemis_pico.uf2
```

Hold BOOTSEL, plug the Pico in, and copy the image onto `RPI-RP2`:

```bash
ls /media/$USER/RPI-RP2 /media/RPI-RP2 2>/dev/null
cp ~/Projects/Artemis/embedded/firmware/build/artemis_pico.uf2 /media/$USER/RPI-RP2/
```

The Pico reboots itself after the copy, `RPI-RP2` disappears, and `/dev/ttyACM0` comes back. Keep the dog still while it boots. IMU init fails if the board is tilted or being handled.

## loop

Boot brings up every row in the device table, then prints `artemis pico 0.1.0`, the current `RATE`, and `STATUS`. The run loop is then Idle or Streaming. Both phases keep each sensor's latest sample. Streaming also transmits those samples on the clock. A device that produced nothing new is sent again from that saved sample.

The Pi chooses the clock. `pico_link` writes `RATE <hz>` from `/artemis/pico/rate`. The contract figure is 100 Hz, so the running command is `RATE 100`. Until a `RATE` arrives, the clock is the highest native rate in the table, which is the LD19 packet rate. `RATE AUTO` returns to that fallback.

UART rows are drained on every pass. The hardware FIFO is 32 bytes, and a slow `RATE` would overflow it if those sensors were only touched on the tick. The ADS1115 is drained on every pass too: one read finishes one foot, and that conversion takes about 8 ms, so a 50 Hz `SNAP` tick cannot keep each foot at 32 Hz. The IMU is read when the clock fires.

IMU init reads one sample and requires the total acceleration to sit between 0.5 g and 1.5 g. If that check fails, the IMU is marked `ERROR` and the loop skips it until `INIT`.

## lines

The Pico answers these lines on USB serial:

- `PING` prints `PONG 0.1.0`.
- `STATUS` prints `STATUS imu=OK ads1115=OK tfluna=OK ld19=OK`, with `NOT_FOUND`, `ERROR`, or `NOT_STARTED` in place of `OK` when a row is not ready.
- `INIT` brings the sensors up again and prints `STATUS`.
- `RATE` prints `RATE <hz> pi` or `RATE <hz> base`.
- `RATE <hz>` sets the clock, 1 to 2000. A bad figure prints `ERR rate`.
- `RATE AUTO` returns to the fallback clock.
- `STREAM ON` starts `SNAP` and `LDP`. `STREAM OFF` stops them.

`SNAP` is `ms seq ax_g ay_g az_g gx_dps gy_dps gz_dps temp_c v0 v1 v2 v3 mask dist_cm strength tfl_temp_c`. `LDP` is `ms` plus 94 hex characters, the 47-byte LD19 packet.

## light

The onboard LED double-flashes at 40 cycles per minute, the slow end of the FAA anti-collision range of 40 to 100. Each cycle is 90 ms on, 90 ms off, 90 ms on, then dark for the rest of 1.5 s. A 10 ms timer keeps that pattern running through bring-up sleeps.
