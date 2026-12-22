# ROS 2 Jazzy image for the Artemis onboard drivers.
# Raspberry Pi OS is Debian 12 and has no Jazzy packages. The workspace is
# bind-mounted at /ws at runtime; see dev.sh.
FROM ros:jazzy-ros-base

# libcamera and TurboJPEG for the OV5647. librealsense is built below for the
# D430. OpenVINO 2022.3.2 is the NCS2 runtime. i2c-tools and can-utils are for
# checking the bus from a shell.
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential \
      ca-certificates \
      can-utils \
      cmake \
      curl \
      i2c-tools \
      libcamera-dev \
      libcamera-ipa \
      libcamera-tools \
      libpugixml1v5 \
      libssl-dev \
      libturbojpeg0-dev \
      libudev-dev \
      libusb-1.0-0 \
      libusb-1.0-0-dev \
      pkg-config \
      python3-colcon-common-extensions \
      ros-jazzy-launch-ros \
    && rm -rf /var/lib/apt/lists/*

# Userspace USB backend: the container shares the Pi kernel, and that kernel
# does not carry the RealSense patches. libusb talks to the D4 board directly.
ARG LIBREALSENSE_VERSION=2.56.5
RUN curl -fsSL -o /tmp/librealsense.tar.gz \
      "https://github.com/realsenseai/librealsense/archive/refs/tags/v${LIBREALSENSE_VERSION}.tar.gz" \
    && mkdir -p /tmp/librealsense \
    && tar -xzf /tmp/librealsense.tar.gz -C /tmp/librealsense --strip-components=1 \
    && cmake -S /tmp/librealsense -B /tmp/librealsense/build \
         -DCMAKE_BUILD_TYPE=Release \
         -DCMAKE_INSTALL_PREFIX=/usr/local \
         -DFORCE_RSUSB_BACKEND=ON \
         -DBUILD_EXAMPLES=OFF \
         -DBUILD_GRAPHICAL_EXAMPLES=OFF \
         -DBUILD_TOOLS=OFF \
         -DBUILD_GLSL_EXTENSIONS=OFF \
         -DBUILD_PYTHON_BINDINGS=OFF \
         -DBUILD_WITH_OPENMP=OFF \
         -DCHECK_FOR_UPDATES=OFF \
    && cmake --build /tmp/librealsense/build -j "$(nproc)" \
    && cmake --install /tmp/librealsense/build \
    && ldconfig \
    && rm -rf /tmp/librealsense /tmp/librealsense.tar.gz

# Last OpenVINO release with the MYRIAD plugin. This ARM64 runtime archive
# includes libopenvino_intel_myriad_plugin.so. The image is aarch64 only.
ARG OPENVINO_BUILD=2022.3.2.9279.e2c7e4d7b4d
ARG OPENVINO_SHA256=6a02eaf763418e398e1e833462dca2c8e49ebf942a49f5642d93378710c01d51
RUN test "$(uname -m)" = aarch64 \
    && curl -fsSL -o /tmp/openvino.tgz \
      "https://storage.openvinotoolkit.org/repositories/openvino/packages/2022.3.2/linux/l_openvino_toolkit_debian9_${OPENVINO_BUILD}_arm64.tgz" \
    && echo "${OPENVINO_SHA256}  /tmp/openvino.tgz" | sha256sum -c - \
    && mkdir -p /opt/intel \
    && tar -xzf /tmp/openvino.tgz -C /opt/intel \
    && mv "/opt/intel/l_openvino_toolkit_debian9_${OPENVINO_BUILD}_arm64" /opt/intel/openvino \
    && test -f /opt/intel/openvino/runtime/lib/aarch64/libopenvino_intel_myriad_plugin.so \
    && echo /opt/intel/openvino/runtime/lib/aarch64 > /etc/ld.so.conf.d/openvino.conf \
    && ldconfig \
    && rm -f /tmp/openvino.tgz

ENV INTEL_OPENVINO_DIR=/opt/intel/openvino
ENV OpenVINO_DIR=/opt/intel/openvino/runtime/cmake
ENV LD_LIBRARY_PATH=/opt/intel/openvino/runtime/lib/aarch64

# Run as the host user so colcon's build/ install/ log/ stay owned by them.
# The base image already has uid 1000 (ubuntu); only add a user for other uids.
ARG UID=1000
ARG GID=1000
RUN getent group "${GID}" >/dev/null || groupadd -g "${GID}" dev; \
    getent passwd "${UID}" >/dev/null || useradd -m -u "${UID}" -g "${GID}" -s /bin/bash dev

RUN printf '%s\n' \
      'source /opt/intel/openvino/setupvars.sh >/dev/null' \
      'source /opt/ros/jazzy/setup.bash' \
      '[ -f /ws/install/setup.bash ] && source /ws/install/setup.bash' \
      >> /etc/bash.bashrc

USER ${UID}:${GID}
WORKDIR /ws
