cmake_minimum_required(VERSION 3.18)
project(artemis_mlx90640_driver CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)

# EEPROM unpack and temperature math: plain C++, no ROS and no I2C, so the tests can use it.
add_library(artemis_mlx90640 STATIC src/mlx90640.cpp)
target_include_directories(artemis_mlx90640 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(artemis_mlx90640_bus STATIC src/i2c_device.cpp src/sensor.cpp)
target_include_directories(artemis_mlx90640_bus PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(artemis_mlx90640_bus PUBLIC artemis_mlx90640)

add_executable(mlx90640_node src/mlx90640_node.cpp)
target_link_libraries(mlx90640_node PRIVATE
  artemis_mlx90640_bus
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
)

install(TARGETS mlx90640_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config launch DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  add_executable(mlx90640_test test/mlx90640_test.cpp)
  target_link_libraries(mlx90640_test PRIVATE artemis_mlx90640)
  add_test(NAME mlx90640_test COMMAND mlx90640_test)
endif()

ament_package()
