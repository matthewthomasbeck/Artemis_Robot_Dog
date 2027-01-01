#!/usr/bin/env bash
# Check that the Jazzy container can see CPU and MYRIAD.
# MYRIAD is the Intel NCS2. Run this on the Pi host.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
CONTAINER=artemis-onboard-dev

DOCKER=(docker)
docker info >/dev/null 2>&1 || DOCKER=(sudo docker)

"${DOCKER[@]}" cp "$HERE/query_openvino.cpp" "$CONTAINER:/tmp/query_openvino.cpp"
"${DOCKER[@]}" exec "$CONTAINER" bash -lc '
  source /opt/intel/openvino/setupvars.sh >/dev/null
  g++ -std=c++17 \
    -I/opt/intel/openvino/runtime/include \
    /tmp/query_openvino.cpp \
    -L/opt/intel/openvino/runtime/lib/aarch64 \
    -lopenvino \
    -o /tmp/query_openvino
  /tmp/query_openvino
'
