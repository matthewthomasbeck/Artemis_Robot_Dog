#include <iostream>
#include <openvino/openvino.hpp>

int main()
{
  ov::Core core;
  for (const auto & device : core.get_available_devices()) {
    std::cout << device << '\n';
  }
  return 0;
}
