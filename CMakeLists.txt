cmake_minimum_required(VERSION 3.16)
project(ncage CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(NCAGE_BUNDLE "On macOS, build NCage.app instead of a plain executable" ON)
option(NCAGE_O2 "Optimise with -O2" ON)
option(NCAGE_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)
find_package(GLEW REQUIRED)

# Files the game opens at runtime.
set(NCAGE_RESOURCE_FILES resources/shader.txt resources/parameters.cfg)
file(GLOB NCAGE_TEXTURES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/textures/*.bmp")

if(APPLE AND NCAGE_BUNDLE)
  add_executable(ncage MACOSX_BUNDLE src/main.cpp ${NCAGE_RESOURCE_FILES} ${NCAGE_TEXTURES})
  set_source_files_properties(${NCAGE_RESOURCE_FILES}
    PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  set_source_files_properties(${NCAGE_TEXTURES}
    PROPERTIES MACOSX_PACKAGE_LOCATION Resources/textures)
  set_target_properties(ncage PROPERTIES
    OUTPUT_NAME NCage
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/Info.plist.in"
    MACOSX_BUNDLE_BUNDLE_NAME NCage
    MACOSX_BUNDLE_GUI_IDENTIFIER org.ncage.NCage
    MACOSX_BUNDLE_BUNDLE_VERSION 1.0
    MACOSX_BUNDLE_SHORT_VERSION_STRING 1.0)
else()
  add_executable(ncage src/main.cpp)
  # Plain build: copy the resources next to the binary.
  add_custom_command(TARGET ncage POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:ncage>/textures"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${NCAGE_RESOURCE_FILES} "$<TARGET_FILE_DIR:ncage>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${NCAGE_TEXTURES} "$<TARGET_FILE_DIR:ncage>/textures"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    VERBATIM)
endif()

# Last-resort fallback for running a binary whose resources weren't copied.
target_compile_definitions(ncage PRIVATE
  NCAGE_SOURCE_RESOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources")

if(NCAGE_O2)
  target_compile_options(ncage PRIVATE -O2)
endif()

if(NCAGE_SANITIZE)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    message(WARNING "Apple clang's ASan runtime hangs at startup on recent macOS; configure with Homebrew LLVM (see README).")
  endif()
  target_compile_options(ncage PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -g)
  target_link_options(ncage PRIVATE -fsanitize=address,undefined)
endif()

if(APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  set_source_files_properties(src/platform/PlatformMac.mm PROPERTIES
    COMPILE_OPTIONS "-fno-objc-msgsend-selector-stubs;-fno-objc-msgsend-class-selector-stubs")
endif()

target_include_directories(ncage PRIVATE src)

target_compile_options(ncage PRIVATE -Wall -Wextra -Wno-sign-compare -Wno-unused-parameter)
# Bounds-checked standard containers; violations stop the program instead of corrupting memory.
target_compile_definitions(ncage PRIVATE
  $<IF:$<CONFIG:Debug>,_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE,_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST>)
target_link_libraries(ncage PRIVATE OpenGL::GL GLUT::GLUT GLEW::GLEW)

if(APPLE)
  enable_language(OBJCXX)
  target_sources(ncage PRIVATE src/platform/PlatformMac.mm)
  target_link_libraries(ncage PRIVATE "-framework Cocoa")
endif()

if(APPLE)
  target_compile_definitions(ncage PRIVATE GL_SILENCE_DEPRECATION)
endif()

find_program(CLANG_FORMAT clang-format HINTS /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin)
find_program(CLANG_TIDY clang-tidy HINTS /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin)
file(GLOB_RECURSE NCAGE_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.mm")

if(CLANG_FORMAT)
  add_custom_target(format
    COMMAND ${CLANG_FORMAT} -i --style=file ${NCAGE_SOURCES}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
  add_custom_target(format-check
    COMMAND ${CLANG_FORMAT} --dry-run --Werror --style=file ${NCAGE_SOURCES}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
endif()

if(CLANG_TIDY)
  set(NCAGE_TIDY_UNITS src/main.cpp)
  if(APPLE)
    list(APPEND NCAGE_TIDY_UNITS src/platform/PlatformMac.mm)
  endif()
  add_custom_target(lint
    COMMAND ${CLANG_TIDY} -p "${CMAKE_BINARY_DIR}" --quiet ${NCAGE_TIDY_UNITS}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
endif()
