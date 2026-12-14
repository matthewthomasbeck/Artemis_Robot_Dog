#pragma once

#include "artemis/cameras/frame.hpp"

namespace artemis::cameras {

class Thermal : public Driver {
 public:
    Spec spec() const override;

    bool open() override;

    bool capture() override;
};

}  // namespace artemis::cameras
