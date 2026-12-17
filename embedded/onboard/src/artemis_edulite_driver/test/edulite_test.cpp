// Hardware-free checks of the EduLite command mapping. The frame codec is unwritten.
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

void testCodecRefuses()
{
  CanFrame frame;
  std::memset(&frame, 0xA5, sizeof(frame));
  CanFrame before;
  std::memcpy(&before, &frame, sizeof(frame));
  CHECK(!encodePosition(0, 1.0, frame));
  CHECK(std::memcmp(&frame, &before, sizeof(frame)) == 0);
  CHECK(!encodePosition(-1, 0.0, frame));
  CHECK(std::memcmp(&frame, &before, sizeof(frame)) == 0);
  CHECK(!encodePosition(kJointCount, 0.0, frame));
  CHECK(std::memcmp(&frame, &before, sizeof(frame)) == 0);

  int index = 3;
  double position = 4.0;
  CHECK(!decodeStatus(frame, index, position));
  CHECK(index == 3);
  CHECK(position == 4.0);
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
  testCodecRefuses();
  testContractedOrder();
  testNamesAndRejection();
  if (g_failures != 0) {
    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    return 1;
  }
  std::printf("%d checks, 0 failed\n", g_checks);
  return 0;
}
