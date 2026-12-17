cmake_minimum_required(VERSION 3.18)
project(artemis_edulite_driver CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)

add_library(artemis_edulite STATIC src/edulite.cpp)
target_include_directories(artemis_edulite PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(edulite_node src/edulite_node.cpp src/socket_can.cpp)
target_link_libraries(edulite_node PRIVATE
  artemis_edulite
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
)

install(TARGETS edulite_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config launch DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  add_executable(edulite_test test/edulite_test.cpp)
  target_link_libraries(edulite_test PRIVATE artemis_edulite)
  add_test(NAME edulite_test COMMAND edulite_test)
endif()

ament_package()
