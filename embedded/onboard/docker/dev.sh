#!/usr/bin/env bash
# ROS 2 Jazzy container for embedded/onboard. The workspace is this directory's
# parent, mounted at /ws.
#
#   dev.sh image          build the image
#   dev.sh up             start the container (host network, workspace at /ws)
#   dev.sh down           remove the container
#   dev.sh shell          interactive shell inside it
#   dev.sh <cmd...>       run a command with ROS sourced, for example
#                           dev.sh colcon build
#                           dev.sh ros2 launch artemis_d430_driver d430_driver.launch.py
#
# Host networking is what makes SocketCAN can0 visible. The host still brings
# the interface up: ip link set can0 up type can bitrate 1000000
set -euo pipefail

IMAGE=artemis-onboard-dev:jazzy
CONTAINER=artemis-onboard-dev
WS="$(cd "$(dirname "$0")/.." && pwd)"

DOCKER=(docker)
docker info >/dev/null 2>&1 || DOCKER=(sudo docker)

# -t is only for an interactive shell. On a short exec it can drop the
# command output when the pseudo-TTY closes.
TTY=(-i)
SHELL_TTY=(-i)
[ -t 0 ] && [ -t 1 ] && SHELL_TTY+=(-t -e "TERM=${TERM:-xterm}")

exists() { "${DOCKER[@]}" container inspect "$CONTAINER" >/dev/null 2>&1; }
running() { [ "$("${DOCKER[@]}" container inspect -f '{{.State.Running}}' "$CONTAINER" 2>/dev/null)" = true ]; }

case "${1:-}" in
  image)
    "${DOCKER[@]}" build --build-arg UID="$(id -u)" --build-arg GID="$(id -g)" \
      -t "$IMAGE" "$WS/docker"
    ;;
  up)
    "${DOCKER[@]}" image inspect "$IMAGE" >/dev/null 2>&1 || "$0" image
    if running; then
      echo "$CONTAINER is already running"
    elif exists; then
      "${DOCKER[@]}" start "$CONTAINER" >/dev/null
    else
      devices=()
      # MLX90640 on I2C bus 1. The camera nodes are the CSI pipeline libcamera opens.
      for dev in /dev/i2c-1 /dev/ttyACM* /dev/media* /dev/video* /dev/v4l-subdev* /dev/dma_heap/*; do
        [ -e "$dev" ] && devices+=(--device "$dev")
      done
      for group in i2c video plugdev dialout; do
        gid="$(getent group "$group" | cut -d: -f3 || true)"
        [ -n "$gid" ] && devices+=(--group-add "$gid")
      done
      [ -d /run/udev ] && devices+=(-v /run/udev:/run/udev:ro)
      # D430: librealsense uses libusb. The host udev rule is docker/99-realsense-libusb.rules.
      # NCS2: OpenVINO MYRIAD uses libusb. The host udev rule is docker/97-myriad-usbboot.rules.
      # USB major 189 lets the container open the stick after it re-enumerates from f63b to 2485.
      # The CANable stays on the host (gs_usb -> can0). This mount does not take that driver.
      [ -d /dev/bus/usb ] && devices+=(-v /dev/bus/usb:/dev/bus/usb)
      "${DOCKER[@]}" run -d --init --name "$CONTAINER" \
        --network host --ipc host \
        --device-cgroup-rule "c 189:* rmw" \
        -v "$WS:/ws" \
        "${devices[@]}" \
        "$IMAGE" sleep infinity >/dev/null
    fi
    ;;
  down)
    if exists; then
      "${DOCKER[@]}" rm -f "$CONTAINER" >/dev/null
    fi
    ;;
  shell)
    "${DOCKER[@]}" exec "${SHELL_TTY[@]}" "$CONTAINER" bash
    ;;
  "")
    sed -n '2,12p' "$0" | sed 's/^# \{0,1\}//'
    exit 1
    ;;
  *)
    "${DOCKER[@]}" exec "${TTY[@]}" "$CONTAINER" bash -c \
      'source /opt/intel/openvino/setupvars.sh >/dev/null
       source /opt/ros/jazzy/setup.bash
       [ -f install/setup.bash ] && source install/setup.bash
       exec "$@"' bash "$@"
    ;;
esac
