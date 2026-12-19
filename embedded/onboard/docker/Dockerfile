# ROS 2 Jazzy image for the Artemis onboard drivers.
# Raspberry Pi OS is Debian 12 and has no Jazzy packages. The workspace is
# bind-mounted at /ws at runtime; see dev.sh.
FROM ros:jazzy-ros-base

# libcamera and TurboJPEG for the OV5647. librealsense is built below for the
# D430. i2c-tools and can-utils are for checking the bus from a shell.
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
      libssl-dev \
      libturbojpeg0-dev \
      libudev-dev \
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

# Run as the host user so colcon's build/ install/ log/ stay owned by them.
# The base image already has uid 1000 (ubuntu); only add a user for other uids.
ARG UID=1000
ARG GID=1000
RUN getent group "${GID}" >/dev/null || groupadd -g "${GID}" dev; \
    getent passwd "${UID}" >/dev/null || useradd -m -u "${UID}" -g "${GID}" -s /bin/bash dev

RUN printf '%s\n' \
      'source /opt/ros/jazzy/setup.bash' \
      '[ -f /ws/install/setup.bash ] && source /ws/install/setup.bash' \
      >> /etc/bash.bashrc

USER ${UID}:${GID}
WORKDIR /ws
