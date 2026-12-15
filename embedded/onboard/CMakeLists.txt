cmake_minimum_required(VERSION 3.16)
project(artemis_onboard)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)

add_library(artemis_core STATIC
  src/contract.cpp
  src/observation.cpp
  src/safety.cpp
  src/pico/protocol.cpp
  src/pico/link.cpp
  src/actuators/codec.cpp
  src/actuators/bus.cpp
  src/cameras/thermal.cpp
  src/cameras/depth.cpp
  src/cameras/arducam.cpp
  src/control/hold.cpp
  src/control/policy.cpp
)
target_include_directories(artemis_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_options(artemis_core PRIVATE -Wall -Wextra)

function(artemis_node name)
  add_executable(${name} ${ARGN})
  target_compile_options(${name} PRIVATE -Wall -Wextra)
  target_link_libraries(${name} artemis_core)
  ament_target_dependencies(${name} rclcpp sensor_msgs std_msgs)
  install(TARGETS ${name} DESTINATION lib/${PROJECT_NAME})
endfunction()

artemis_node(pico_link src/pico/main.cpp)
artemis_node(actuators src/actuators/main.cpp)
artemis_node(cameras src/cameras/main.cpp)
artemis_node(control src/control/main.cpp)
artemis_node(gateway_link src/gateway_link/main.cpp src/gateway_link/report.cpp)

install(DIRECTORY launch config DESTINATION share/${PROJECT_NAME})

ament_package()
