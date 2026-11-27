cmake_minimum_required(VERSION 3.16)
project(ncage CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)   # gnu++11, as the original Dev-C++ build used

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)
find_package(GLEW REQUIRED)

# The whole program is a single translation unit: main.cpp pulls in every header
# (and Instancing.cpp) via Include.h.
add_executable(ncage old/main.cpp)

target_include_directories(ncage PRIVATE old)
target_link_libraries(ncage PRIVATE OpenGL::GL GLUT::GLUT GLEW::GLEW)

if(APPLE)
  target_compile_definitions(ncage PRIVATE GL_SILENCE_DEPRECATION)
endif()
