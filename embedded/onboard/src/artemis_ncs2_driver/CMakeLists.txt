cmake_minimum_required(VERSION 3.18)
project(artemis_ncs2_driver CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(OpenVINO REQUIRED)

# Tensor packing and topic names: plain C++, no ROS and no OpenVINO, so the tests can use them.
add_library(artemis_ncs2 STATIC src/tensor.cpp)
target_include_directories(artemis_ncs2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(ncs2_node src/ncs2_node.cpp)
target_include_directories(ncs2_node PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ncs2_node PRIVATE
  artemis_ncs2
  rclcpp::rclcpp
  ${std_msgs_TARGETS}
  openvino::runtime
)

install(TARGETS ncs2_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config launch DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  add_executable(tensor_test test/tensor_test.cpp)
  target_link_libraries(tensor_test PRIVATE artemis_ncs2)
  add_test(NAME tensor_test COMMAND tensor_test)
endif()

ament_package()
