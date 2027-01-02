#include "artemis_control/health.hpp"

#include <fstream>

namespace artemis_control
{

namespace
{

constexpr double kImuStaleS = 0.20;
constexpr double kFeetStaleS = 0.20;
constexpr double kJointStaleS = 0.20;
constexpr double kPiHotC = 80.0;
constexpr double kPiDangerC = 85.0;

double piTempC()
{
  std::ifstream in("/sys/class/thermal/thermal_zone0/temp");
  int milli = 0;
  if (!(in >> milli)) {
    return -1.0;
  }
  return static_cast<double>(milli) / 1000.0;
}

}  // namespace

void Health::setHardwareTesting(bool on)
{
  hardware_testing_ = on;
}

void Health::check(const RobotState & state, Fsm & fsm)
{
  const Sample & sample = state.sample();
  const double temp = piTempC();
  if (temp >= kPiDangerC) {
    fsm.enterFault();
    return;
  }

  const bool imu_stale = sample.have_imu && ageS(sample.imu_time, true) > kImuStaleS;
  const bool feet_stale = sample.have_feet && ageS(sample.feet_time, true) > kFeetStaleS;
  const bool joints_stale = sample.have_joints && ageS(sample.joints_time, true) > kJointStaleS;

  if (hardware_testing_) {
    return;
  }

  if (!sample.have_imu || imu_stale || feet_stale || joints_stale) {
    fsm.enterFault();
    return;
  }
  if (temp >= kPiHotC && fsm.mode() != Mode::Idle && fsm.mode() != Mode::Stop) {
    fsm.enterStand();
  }
}

}  // namespace artemis_control
