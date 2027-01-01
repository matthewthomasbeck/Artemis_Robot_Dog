// Hardware-free checks of artemis.yaml loading. Exits non-zero if anything fails.

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>

#include "artemis_control/config.hpp"

using namespace artemis_control;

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

#define CHECK(expr) check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

std::string writeTemp(const std::string & body)
{
  const std::string path = "/tmp/artemis_control_config_test.yaml";
  std::ofstream out(path);
  out << body;
  return path;
}

}  // namespace

int main()
{
  const std::string path = writeTemp(
    "pico:\n"
    "  rate_hz: 50\n"
    "  stream: true\n"
    "raspberrypi:\n"
    "  rate_hz: 50\n"
    "  mode: hardware_testing\n");
  const RobotConfig config = loadRobotConfig(path);
  CHECK(config.pico_rate_hz == 50);
  CHECK(config.pico_stream);
  CHECK(config.rate_hz == 50);
  CHECK(config.mode == "hardware_testing");

  const char * robot = std::getenv("ARTEMIS_CONFIG");
  if (robot != nullptr) {
    const RobotConfig live = loadRobotConfig(robot);
    CHECK(live.pico_rate_hz == 50);
    CHECK(live.pico_stream);
    CHECK(live.rate_hz == 50);
    CHECK(live.mode == "hardware_testing");
  }

  bool threw = false;
  try {
    loadRobotConfig("/tmp/artemis_control_missing.yaml");
  } catch (const std::runtime_error &) {
    threw = true;
  }
  CHECK(threw);

  threw = false;
  try {
    loadRobotConfig(writeTemp("pico:\n  rate_hz: 0\n  stream: true\n"));
  } catch (const std::runtime_error &) {
    threw = true;
  }
  CHECK(threw);

  if (g_failures == 0) {
    std::printf("ok %d checks\n", g_checks);
    return 0;
  }
  std::printf("%d of %d checks failed\n", g_failures, g_checks);
  return 1;
}
