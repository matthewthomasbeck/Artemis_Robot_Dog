cmake_minimum_required(VERSION 3.18)
project(artemis_d430_driver CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(realsense2 REQUIRED)

add_library(artemis_d430 STATIC src/depth_image.cpp)
target_include_directories(artemis_d430 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(d430_node src/d430_node.cpp)
target_include_directories(d430_node PRIVATE ${realsense2_INCLUDE_DIR})
target_link_libraries(d430_node PRIVATE
  artemis_d430
  ${realsense2_LIBRARY}
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
)

install(TARGETS d430_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config launch DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  add_executable(depth_test test/depth_test.cpp)
  target_link_libraries(depth_test PRIVATE artemis_d430)
  add_test(NAME depth_test COMMAND depth_test)
endif()

ament_package()
