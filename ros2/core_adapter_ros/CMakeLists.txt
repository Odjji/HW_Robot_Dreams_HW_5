cmake_minimum_required(VERSION 3.16)
project(core_adapter_ros LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(drop_interfaces REQUIRED)

# Вимикаємо збірку тестів ядра при використанні як підпроєкт
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../ ${CMAKE_CURRENT_BINARY_DIR}/core_build EXCLUDE_FROM_ALL)

add_executable(core_adapter_node src/core_adapter_node.cpp ${CMAKE_CURRENT_SOURCE_DIR}/../../src/adapter_logic.cpp)
target_compile_options(core_adapter_node PRIVATE -Wall -Wextra)
target_include_directories(core_adapter_node PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
target_link_libraries(core_adapter_node
  core
  rclcpp::rclcpp
  ${drop_interfaces_TARGETS}
)

install(TARGETS core_adapter_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config launch DESTINATION share/${PROJECT_NAME})

ament_package()
