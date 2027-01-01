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

add_library(artemis_control_config STATIC src/config.cpp)
target_include_directories(artemis_control_config PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(control_node src/control_node.cpp)
target_include_directories(control_node PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(control_node PRIVATE
  artemis_control_config
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
  ${std_msgs_TARGETS}
)

install(TARGETS control_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  add_executable(config_test test/config_test.cpp)
  target_link_libraries(config_test PRIVATE artemis_control_config)
  add_test(NAME config_test COMMAND config_test)
endif()

ament_package()
