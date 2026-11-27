cmake_minimum_required(VERSION 3.16)
project(ncage CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)   # gnu++11, as the original Dev-C++ build used

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(NCAGE_BUNDLE "On macOS, build NCage.app instead of a plain executable" ON)
option(NCAGE_O2 "Optimise with -O2 like the original build (no -march=native)" ON)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)
find_package(GLEW REQUIRED)

# Runtime resources, opened relative to the CWD. main() chdirs to wherever they
# are (see Platform_ChdirToResources in old/Platform.h). The .psd sources are
# deliberately not shipped.
set(NCAGE_RESOURCE_FILES old/shader.txt old/parameters.cfg)
file(GLOB NCAGE_TEXTURES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/old/Textures/*.bmp")

# The whole program is a single translation unit: main.cpp pulls in every header
# (and Instancing.cpp) via Include.h.
if(APPLE AND NCAGE_BUNDLE)
  add_executable(ncage MACOSX_BUNDLE old/main.cpp ${NCAGE_RESOURCE_FILES} ${NCAGE_TEXTURES})
  set_source_files_properties(${NCAGE_RESOURCE_FILES}
    PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  set_source_files_properties(${NCAGE_TEXTURES}
    PROPERTIES MACOSX_PACKAGE_LOCATION Resources/Textures)
  # Retina: NSHighResolutionCapable is false (see old/Info.plist.in). The world
  # shader maps gl_FragCoord (backing pixels) to cells using ScrH, and
  # glViewport/glOrtho/mouse coords all use GLUT window sizes (points). Those
  # only agree when the backing store is 1x, so the app is kept low-res and
  # macOS scales it up on Retina displays.
  set_target_properties(ncage PROPERTIES
    OUTPUT_NAME NCage
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/old/Info.plist.in"
    MACOSX_BUNDLE_BUNDLE_NAME NCage
    MACOSX_BUNDLE_GUI_IDENTIFIER org.ncage.NCage
    MACOSX_BUNDLE_BUNDLE_VERSION 1.0
    MACOSX_BUNDLE_SHORT_VERSION_STRING 1.0)
else()
  add_executable(ncage old/main.cpp)
  # Plain build: copy the resources next to the binary.
  add_custom_command(TARGET ncage POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:ncage>/Textures"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${NCAGE_RESOURCE_FILES} "$<TARGET_FILE_DIR:ncage>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${NCAGE_TEXTURES} "$<TARGET_FILE_DIR:ncage>/Textures"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    VERBATIM)
endif()

# Last-resort fallback for running a binary whose resources weren't copied.
target_compile_definitions(ncage PRIVATE
  NCAGE_SOURCE_RESOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/old")

if(NCAGE_O2)
  target_compile_options(ncage PRIVATE -O2)
endif()

target_include_directories(ncage PRIVATE old)
target_link_libraries(ncage PRIVATE OpenGL::GL GLUT::GLUT GLEW::GLEW)

if(APPLE)
  target_compile_definitions(ncage PRIVATE GL_SILENCE_DEPRECATION)
endif()
