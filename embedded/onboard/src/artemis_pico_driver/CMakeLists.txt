cmake_minimum_required(VERSION 3.18)
project(artemis_pico_driver CXX)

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

add_library(artemis_pico STATIC src/packet.cpp)
target_include_directories(artemis_pico PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(pico_link_node src/pico_node.cpp src/serial_port.cpp)
target_link_libraries(pico_link_node PRIVATE
  artemis_pico
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
  ${std_msgs_TARGETS}
)

install(TARGETS pico_link_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config launch DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  add_executable(packet_test test/packet_test.cpp)
  target_link_libraries(packet_test PRIVATE artemis_pico)
  add_test(NAME packet_test COMMAND packet_test)
endif()

ament_package()
