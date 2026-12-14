#include "artemis/observation.hpp"

namespace artemis {

double quantize_position(double, int) { return 0.0; }

void specific_force(double, double, double, double, const double*, double out_m_s2[3]) {
    out_m_s2[0] = 0.0;
    out_m_s2[1] = 0.0;
    out_m_s2[2] = 0.0;
}

void gyro_rad_s(double, double, double, const double*, double out_rad_s[3]) {
    out_rad_s[0] = 0.0;
    out_rad_s[1] = 0.0;
    out_rad_s[2] = 0.0;
}

void pack(Observation&) {}

}  // namespace artemis
