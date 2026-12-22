// Hardware-free checks of tensor packing and topic names. Exits non-zero if anything fails.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "artemis_ncs2_driver/tensor.hpp"

using namespace artemis_ncs2_driver;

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

#define CHECK(expr) check((expr), #expr, __FILE__, __LINE__)

void testTopicToken()
{
  CHECK(topicToken("observation") == "observation");
  CHECK(topicToken("input.1") == "input_1");
  CHECK(topicToken("123") == "p123");
  CHECK(topicToken("") == "p");
}

void testShape()
{
  CHECK(elementCount({}) == 1);
  CHECK(elementCount({1, 34}) == 34);
  CHECK(shapeText({1, 12}) == "1x12");
  std::string error;
  CHECK(matchCount(34, {1, 34}, error));
  CHECK(!matchCount(12, {1, 34}, error));
}

void testHalf()
{
  const float in[] = {0.f, 1.f, -2.f, 0.5f};
  std::uint16_t half[4] = {};
  float out[4] = {};
  f32ToF16(in, half, 4);
  f16ToF32(half, out, 4);
  for (int i = 0; i < 4; ++i) {
    CHECK(std::fabs(out[i] - in[i]) < 1e-3f);
  }
}

}  // namespace

int main()
{
  testTopicToken();
  testShape();
  testHalf();
  if (g_failures != 0) {
    std::printf("%d/%d checks failed\n", g_failures, g_checks);
    return 1;
  }
  std::printf("%d checks passed\n", g_checks);
  return 0;
}
