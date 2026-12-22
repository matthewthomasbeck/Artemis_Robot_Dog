#include "artemis_ncs2_driver/tensor.hpp"

#include <cctype>
#include <cstring>

namespace artemis_ncs2_driver
{

std::string topicToken(const std::string & name)
{
  std::string out;
  out.reserve(name.size());
  for (unsigned char c : name) {
    if (std::isalnum(c) != 0) {
      out.push_back(static_cast<char>(c));
    } else if (out.empty() || out.back() != '_') {
      out.push_back('_');
    }
  }
  while (!out.empty() && out.back() == '_') {
    out.pop_back();
  }
  if (out.empty() || std::isdigit(static_cast<unsigned char>(out.front())) != 0) {
    out.insert(out.begin(), 'p');
  }
  return out;
}

std::size_t elementCount(const std::vector<std::size_t> & shape)
{
  std::size_t count = 1;
  for (std::size_t dim : shape) {
    count *= dim;
  }
  return count;
}

std::string shapeText(const std::vector<std::size_t> & shape)
{
  if (shape.empty()) {
    return "1";
  }
  std::string out;
  for (std::size_t i = 0; i < shape.size(); ++i) {
    if (i > 0) {
      out.push_back('x');
    }
    out += std::to_string(shape[i]);
  }
  return out;
}

bool matchCount(std::size_t data_size, const std::vector<std::size_t> & shape, std::string & error)
{
  const std::size_t expected = elementCount(shape);
  if (data_size == expected) {
    return true;
  }
  error = "tensor has " + std::to_string(data_size) + " values, model wants " +
    std::to_string(expected) + " (" + shapeText(shape) + ")";
  return false;
}

void f32ToF16(const float * in, std::uint16_t * out, std::size_t count)
{
  for (std::size_t i = 0; i < count; ++i) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &in[i], sizeof(bits));
    const std::uint32_t sign = (bits >> 16) & 0x8000u;
    std::int32_t exponent = static_cast<std::int32_t>((bits >> 23) & 0xffu) - 127 + 15;
    std::uint32_t mantissa = bits & 0x7fffffu;
    if (exponent <= 0) {
      if (exponent < -10) {
        out[i] = static_cast<std::uint16_t>(sign);
        continue;
      }
      mantissa = (mantissa | 0x800000u) >> (1 - exponent);
      out[i] = static_cast<std::uint16_t>(sign | ((mantissa + 0x1000u) >> 13));
      continue;
    }
    if (exponent >= 31) {
      out[i] = static_cast<std::uint16_t>(sign | 0x7c00u);
      continue;
    }
    out[i] = static_cast<std::uint16_t>(
      sign | (static_cast<std::uint32_t>(exponent) << 10) | ((mantissa + 0x1000u) >> 13));
  }
}

void f16ToF32(const std::uint16_t * in, float * out, std::size_t count)
{
  for (std::size_t i = 0; i < count; ++i) {
    const std::uint32_t half = in[i];
    const std::uint32_t sign = (half & 0x8000u) << 16;
    std::uint32_t exponent = (half >> 10) & 0x1fu;
    std::uint32_t mantissa = half & 0x3ffu;
    std::uint32_t bits = 0;
    if (exponent == 0) {
      if (mantissa == 0) {
        bits = sign;
      } else {
        exponent = 127 - 15 + 1;
        while ((mantissa & 0x400u) == 0) {
          mantissa <<= 1;
          --exponent;
        }
        mantissa &= 0x3ffu;
        bits = sign | (exponent << 23) | (mantissa << 13);
      }
    } else if (exponent == 31) {
      bits = sign | 0x7f800000u | (mantissa << 13);
    } else {
      bits = sign | ((exponent + 127 - 15) << 23) | (mantissa << 13);
    }
    std::memcpy(&out[i], &bits, sizeof(bits));
  }
}

}  // namespace artemis_ncs2_driver
