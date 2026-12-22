#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace artemis_ncs2_driver
{

// ROS topic token from an OpenVINO port name. Non-alphanumeric bytes become '_'.
std::string topicToken(const std::string & name);

// Product of the shape. Empty shape is one scalar.
std::size_t elementCount(const std::vector<std::size_t> & shape);

// "1x34x12" for logs and the io description.
std::string shapeText(const std::vector<std::size_t> & shape);

// True when data holds exactly the elements the shape names.
bool matchCount(std::size_t data_size, const std::vector<std::size_t> & shape, std::string & error);

void f32ToF16(const float * in, std::uint16_t * out, std::size_t count);
void f16ToF32(const std::uint16_t * in, float * out, std::size_t count);

}  // namespace artemis_ncs2_driver
