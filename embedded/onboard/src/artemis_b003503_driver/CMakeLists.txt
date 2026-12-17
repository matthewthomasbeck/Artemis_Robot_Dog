cmake_minimum_required(VERSION 3.18)
project(artemis_b003503_driver CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(PkgConfig REQUIRED)
# Ubuntu packages libcamera-dev and libturbojpeg0-dev. Raspberry Pi OS (Debian 12) has no ROS 2
# Jazzy packages, so this is built inside the Jazzy image, where those two are installed.
pkg_check_modules(LIBCAMERA REQUIRED IMPORTED_TARGET libcamera)
pkg_check_modules(TURBOJPEG REQUIRED IMPORTED_TARGET libturbojpeg)

# JPEG and YUV -> RGB: plain C++, no ROS and no camera, so the tests can use it.
add_library(artemis_b003503_jpeg STATIC src/jpeg.cpp)
target_include_directories(artemis_b003503_jpeg PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(artemis_b003503_jpeg PUBLIC PkgConfig::TURBOJPEG)

# The OV5647 through libcamera: plain C++, no ROS.
add_library(artemis_b003503 STATIC src/pi_camera.cpp)
target_include_directories(artemis_b003503 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(artemis_b003503 PUBLIC PkgConfig::LIBCAMERA)

add_executable(b003503_node src/camera_node.cpp)
target_link_libraries(b003503_node PRIVATE
  artemis_b003503
  artemis_b003503_jpeg
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
  ${std_srvs_TARGETS}
)

install(TARGETS b003503_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config launch DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  add_executable(camera_test test/camera_test.cpp)
  target_link_libraries(camera_test PRIVATE artemis_b003503_jpeg)
  add_test(NAME camera_test COMMAND camera_test)
endif()

ament_package()
