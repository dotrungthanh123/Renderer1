cmake_minimum_required(VERSION 3.24)
project(vk_renderer CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Write build/compile_commands.json so the editor sees the real compiler flags.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Vulkan REQUIRED COMPONENTS glslc)

# Use an installed GLFW if there is one, otherwise download it.
find_package(glfw3 QUIET)
if(NOT glfw3_FOUND)
  include(FetchContent)
  FetchContent_Declare(glfw
    URL https://github.com/glfw/glfw/releases/download/3.5.1/glfw-3.5.1.zip)
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(glfw)
endif()

add_executable(app main.cpp platform_glfw.cpp)
add_executable(scratch scratch.cpp)
target_link_libraries(app PRIVATE Vulkan::Vulkan glfw)

if(NOT MSVC)
  target_compile_options(app PRIVATE -Wall -Wextra)
endif()