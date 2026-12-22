#!/usr/bin/env bash
# Compile and run query_openvino.cpp inside the Jazzy container.
# Prints one OpenVINO device per line. MYRIAD is the NCS2.
set -euo pipefail
source /opt/intel/openvino/setupvars.sh >/dev/null
g++ -std=c++17 \
  -I/opt/intel/openvino/runtime/include \
  /ws/docker/query_openvino.cpp \
  -L/opt/intel/openvino/runtime/lib/aarch64 \
  -lopenvino \
  -o /tmp/query_openvino
/tmp/query_openvino
