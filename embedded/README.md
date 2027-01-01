# embedded

Pi ROS 2 lives in `onboard/`. Pico firmware lives in `firmware/`. Device facts live in `research/devices.md`.

| Folder | Owns |
|---|---|
| `onboard/` | ROS 2 on the Pi: drivers, `control`, Docker |
| `firmware/` | Pico image, SNAP/LDP, flash steps |
| `research/` | Device table and design notes |

| Process | Role |
|---|---|
| `pico_link` | USB to the Pico |
| `actuators` | CAN to the EduLites |
| `cameras` | CSI, thermal, depth |
| `control` | Pico clock, STREAM ON/OFF |
| `gateway_link` | Camera and JSON off the Pi |

Isaac Sim uses the same topics. Flash and serial lines are in `firmware/README.md`. Pi bring-up is in `onboard/README.md`.
