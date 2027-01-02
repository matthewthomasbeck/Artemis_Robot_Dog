cmake_minimum_required(VERSION 3.18)
project(artemis_control CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)

add_executable(control_node
  src/control_node.cpp
  src/config.cpp
  src/robot_state.cpp
  src/command.cpp
  src/observation.cpp
  src/fsm.cpp
  src/gait.cpp
  src/health.cpp
)
target_include_directories(control_node PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(control_node PRIVATE
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
  ${std_msgs_TARGETS}
)

install(TARGETS control_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})

ament_package()
