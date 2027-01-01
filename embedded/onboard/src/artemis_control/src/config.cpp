#include "artemis_control/config.hpp"

#include <cctype>
#include <fstream>
#include <stdexcept>
#include <string>

namespace artemis_control
{

namespace
{

std::string trim(std::string text)
{
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
    text.erase(text.begin());
  }
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
    text.pop_back();
  }
  return text;
}

std::string stripComment(const std::string & line)
{
  const auto hash = line.find('#');
  if (hash == std::string::npos) {
    return line;
  }
  return line.substr(0, hash);
}

bool parseBool(const std::string & text, bool & out)
{
  if (text == "true" || text == "True" || text == "TRUE") {
    out = true;
    return true;
  }
  if (text == "false" || text == "False" || text == "FALSE") {
    out = false;
    return true;
  }
  return false;
}

bool parseHz(const std::string & text, unsigned & out)
{
  if (text.empty()) {
    return false;
  }
  unsigned value = 0;
  for (char ch : text) {
    if (ch < '0' || ch > '9') {
      return false;
    }
    if (value > 2000u / 10u) {
      return false;
    }
    value = value * 10u + static_cast<unsigned>(ch - '0');
  }
  if (value < 1u || value > 2000u) {
    return false;
  }
  out = value;
  return true;
}

}  // namespace

RobotConfig loadRobotConfig(const std::string & path)
{
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("cannot open " + path);
  }

  RobotConfig config;
  std::string section;
  std::string line;
  bool saw_pico_rate = false;
  bool saw_pico_stream = false;
  bool saw_pi_rate = false;
  bool saw_mode = false;

  while (std::getline(in, line)) {
    line = trim(stripComment(line));
    if (line.empty()) {
      continue;
    }
    if (line.back() == ':' && line.find(' ') == std::string::npos) {
      section = line.substr(0, line.size() - 1);
      continue;
    }
    const auto colon = line.find(':');
    if (colon == std::string::npos) {
      continue;
    }
    const std::string key = trim(line.substr(0, colon));
    const std::string value = trim(line.substr(colon + 1));
    if (section == "pico" && key == "rate_hz") {
      if (!parseHz(value, config.pico_rate_hz)) {
        throw std::runtime_error("pico.rate_hz must be 1 to 2000");
      }
      saw_pico_rate = true;
    } else if (section == "pico" && key == "stream") {
      if (!parseBool(value, config.pico_stream)) {
        throw std::runtime_error("pico.stream must be true or false");
      }
      saw_pico_stream = true;
    } else if (section == "raspberrypi" && key == "rate_hz") {
      if (!parseHz(value, config.rate_hz)) {
        throw std::runtime_error("raspberrypi.rate_hz must be 1 to 2000");
      }
      saw_pi_rate = true;
    } else if (section == "raspberrypi" && key == "mode") {
      if (value.empty()) {
        throw std::runtime_error("raspberrypi.mode is empty");
      }
      config.mode = value;
      saw_mode = true;
    }
  }

  if (!saw_pico_rate || !saw_pico_stream || !saw_pi_rate || !saw_mode) {
    throw std::runtime_error(
      path + " needs pico.rate_hz, pico.stream, raspberrypi.rate_hz, and raspberrypi.mode");
  }
  return config;
}

}  // namespace artemis_control
