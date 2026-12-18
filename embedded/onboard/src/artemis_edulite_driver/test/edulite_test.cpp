// Hardware-free checks of the EduLite command mapping and CAN frames.
// Exits non-zero if anything fails.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "artemis_edulite_driver/edulite.hpp"

using namespace artemis_edulite_driver;

namespace
{

int g_checks = 0;
int g_failures = 0;

void check(bool ok, const char * expr, const char * file, int line)
{
  ++g_checks;
  if (!ok) {
    ++g_failures;
    std::printf("FAIL %s:%d: %s\n", file, line, expr);
  }
}

void checkNear(double actual, double expected, double tol, const char * expr, const char * file, int line)
{
  ++g_checks;
  if (!(std::fabs(actual - expected) <= tol)) {
    ++g_failures;
    std::printf(
      "FAIL %s:%d: %s = %.9g, expected %.9g (+-%g)\n", file, line, expr, actual, expected, tol);
  }
}

#define CHECK(expr) check((expr), #expr, __FILE__, __LINE__)
#define CHECK_NEAR(actual, expected, tol) \
  checkNear((actual), (expected), (tol), #actual, __FILE__, __LINE__)

void testJointOrder()
{
  const char * expected[] = {
    "FL_hip_joint", "FL_thigh_joint", "FL_calf_joint",
    "FR_hip_joint", "FR_thigh_joint", "FR_calf_joint",
    "RL_hip_joint", "RL_thigh_joint", "RL_calf_joint",
    "RR_hip_joint", "RR_thigh_joint", "RR_calf_joint",
  };
  CHECK(kJointCount == 12);
  CHECK(static_cast<int>(kJointNames.size()) == 12);
  for (int i = 0; i < kJointCount; ++i) {
    CHECK(std::string(kJointNames[static_cast<size_t>(i)]) == expected[i]);
    CHECK(jointIndex(expected[i]) == i);
  }
  CHECK(std::string(kJointNames[0]) == "FL_hip_joint");
  CHECK(std::string(kJointNames[11]) == "RR_calf_joint");
  CHECK(jointIndex("nope") == -1);
}

void testFrames()
{
  constexpr uint8_t kHost = 0xAA;
  constexpr uint8_t kMotor = 1;
  CanFrame frame;
  CHECK(encodeRunModePosition(kHost, kMotor, frame));
  CHECK(frame.extended);
  CHECK(frame.len == 8);
  CHECK(frame.id == (1u | (0xAAu << 8) | (18u << 24)));
  CHECK(frame.data[0] == 0x05);
  CHECK(frame.data[1] == 0x70);
  CHECK(frame.data[4] == 1);

  CHECK(encodeEnable(kHost, kMotor, frame));
  CHECK(frame.id == (1u | (0xAAu << 8) | (3u << 24)));
  CHECK(frame.data[0] == 0);
  CHECK(frame.data[7] == 0);

  CanFrame poisoned;
  std::memset(&poisoned, 0xA5, sizeof(poisoned));
  CanFrame before;
  std::memcpy(&before, &poisoned, sizeof(poisoned));
  CHECK(!encodeLocRef(kHost, kMotor, std::numeric_limits<double>::quiet_NaN(), poisoned));
  CHECK(std::memcmp(&poisoned, &before, sizeof(poisoned)) == 0);

  CHECK(encodeLocRef(kHost, kMotor, 1.0, frame));
  CHECK(frame.id == (1u | (0xAAu << 8) | (18u << 24)));
  CHECK(frame.data[0] == 0x16);
  CHECK(frame.data[1] == 0x70);
  CHECK(frame.data[4] == 0x00);
  CHECK(frame.data[5] == 0x00);
  CHECK(frame.data[6] == 0x80);
  CHECK(frame.data[7] == 0x3f);

  CanFrame status;
  status.extended = true;
  status.len = 8;
  status.id = 0xAAu | (2u << 8) | (2u << 24);
  status.data[0] = 0xFF;
  status.data[1] = 0xFF;
  Feedback feedback;
  feedback.position_rad = 123.0;
  CHECK(decodeFeedback(status, kHost, feedback));
  CHECK(feedback.motor_id == 2);
  CHECK_NEAR(feedback.position_rad, 4.0 * 3.14159265358979323846, 1e-9);
  CHECK_NEAR(feedback.velocity_rad_s, -44.0, 1e-9);
  CHECK_NEAR(feedback.torque_nm, -17.0, 1e-9);

  status.data[0] = 0;
  status.data[1] = 0;
  status.data[2] = 0xFF;
  status.data[3] = 0xFF;
  status.data[4] = 0xFF;
  status.data[5] = 0xFF;
  status.data[6] = 0x01;
  status.data[7] = 0x5E;
  status.id |= (0x1u << 16);
  CHECK(decodeFeedback(status, kHost, feedback));
  CHECK_NEAR(feedback.position_rad, -4.0 * 3.14159265358979323846, 1e-9);
  CHECK_NEAR(feedback.velocity_rad_s, 44.0, 1e-6);
  CHECK_NEAR(feedback.torque_nm, 17.0, 1e-6);
  CHECK_NEAR(feedback.temp_c, 35.0, 1e-9);
  CHECK(feedback.faults == 1);

  const double kept = feedback.position_rad;
  status.extended = false;
  CHECK(!decodeFeedback(status, kHost, feedback));
  CHECK(feedback.position_rad == kept);
  status.extended = true;
  CHECK(!decodeFeedback(status, 0x01, feedback));
  CHECK(feedback.position_rad == kept);
}

void testContractedOrder()
{
  std::vector<double> positions(kJointCount);
  for (int i = 0; i < kJointCount; ++i) {
    positions[static_cast<size_t>(i)] = static_cast<double>(i);
  }
  std::vector<JointTarget> targets;
  std::string error;
  CHECK(parseCommand({}, positions, targets, error));
  CHECK(error.empty());
  CHECK(static_cast<int>(targets.size()) == kJointCount);
  for (int i = 0; i < kJointCount; ++i) {
    CHECK(targets[static_cast<size_t>(i)].index == i);
    CHECK(targets[static_cast<size_t>(i)].position_rad == static_cast<double>(i));
  }
}

void testNamesAndRejection()
{
  std::vector<JointTarget> targets;
  std::string error;
  CHECK(parseCommand(
    {"RR_calf_joint", "FL_hip_joint"}, {0.5, -0.25}, targets, error));
  CHECK(error.empty());
  CHECK(targets.size() == 2u);
  CHECK(targets[0].index == 11);
  CHECK_NEAR(targets[0].position_rad, 0.5, 1e-12);
  CHECK(targets[1].index == 0);
  CHECK_NEAR(targets[1].position_rad, -0.25, 1e-12);

  CHECK(parseCommand({"nope", "FL_thigh_joint"}, {1.0, 2.0}, targets, error));
  CHECK(targets.size() == 1u);
  CHECK(targets[0].index == 1);
  CHECK(error.find("nope") != std::string::npos);

  std::vector<double> positions(kJointCount, 0.0);
  positions[3] = std::numeric_limits<double>::quiet_NaN();
  CHECK(parseCommand({}, positions, targets, error));
  CHECK(static_cast<int>(targets.size()) == kJointCount - 1);
  for (const JointTarget & target : targets) {
    CHECK(target.index != 3);
  }
  CHECK(error.find("FR_hip_joint") != std::string::npos);

  positions[3] = std::numeric_limits<double>::infinity();
  CHECK(parseCommand({}, positions, targets, error));
  for (const JointTarget & target : targets) {
    CHECK(target.index != 3);
  }

  CHECK(!parseCommand({}, {1.0, 2.0, 3.0}, targets, error));
  CHECK(targets.empty());
  CHECK(!error.empty());

  targets.push_back(JointTarget{0, 1.0});
  CHECK(!parseCommand({"FL_hip_joint"}, {1.0, 2.0}, targets, error));
  CHECK(targets.empty());

  CHECK(parseCommand({}, {}, targets, error));
  CHECK(targets.empty());
  CHECK(error.empty());
}

}  // namespace

int main()
{
  testJointOrder();
  testFrames();
  testContractedOrder();
  testNamesAndRejection();
  if (g_failures != 0) {
    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    return 1;
  }
  std::printf("%d checks, 0 failed\n", g_checks);
  return 0;
}
