#pragma once

// Three Pi cameras. Each image topic has a camera_info topic.
// Isaac's pinhole and this driver share the contracted field of view.
//
// thermal  thermal_link  mono16  32x24    8 Hz   tenths of a degree C  MLX90640 on Pi I2C1
// depth    depth_link    16UC1   848x480  30 Hz  millimeters           RealSense D430 on USB J2
// camera   camera_link   rgb8    1280x720 30 Hz  Arducam B003503       CSI, horizontal FOV 100°
//
// Vertical FOV is 75° thermal, 58° depth. The Arducam vertical FOV is unmeasured,
// so that camera_info K stays empty. Depth range is 0.195 m to 10 m.

namespace artemis::cameras {

struct Spec {
    const char* name = "";
    const char* link = "";
    const char* encoding = "";
    int width = 0;
    int height = 0;
    int rate_hz = 0;
};

class Driver {
 public:
    virtual ~Driver() = default;

    virtual Spec spec() const = 0;

    virtual bool open() = 0;

    virtual bool capture() = 0;
};

}  // namespace artemis::cameras
