cmake_minimum_required(VERSION 3.15)
project(AsciiRain LANGUAGES CXX)

# Point this at a checkout of https://github.com/resolume/ffgl
set(FFGL_ROOT "" CACHE PATH "Path to the resolume/ffgl SDK checkout")
if(NOT EXISTS "${FFGL_ROOT}/CMakeLists.txt")
  message(FATAL_ERROR "Set -DFFGL_ROOT=/path/to/ffgl")
endif()

if(APPLE)
  # Intel Mac build. Add ;arm64 for a universal binary.
  set(CMAKE_OSX_ARCHITECTURES "x86_64" CACHE STRING "")
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "")
endif()

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_subdirectory("${FFGL_ROOT}" ffgl-sdk EXCLUDE_FROM_ALL)

add_library(AsciiRain MODULE AsciiRain.cpp AsciiRain.h AsciiRainShader.h)
target_link_libraries(AsciiRain PRIVATE ffgl::sdk)
target_include_directories(AsciiRain PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

if(APPLE)
  find_library(OPENGL_FRAMEWORK OpenGL)
  target_link_libraries(AsciiRain PRIVATE ${OPENGL_FRAMEWORK})
  set_target_properties(AsciiRain PROPERTIES
    BUNDLE TRUE
    BUNDLE_EXTENSION bundle
    OUTPUT_NAME "AsciiRain"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.local.ffgl.asciirain"
    MACOSX_BUNDLE_BUNDLE_NAME "ASCII Rain")
elseif(WIN32)
  find_package(GLEW REQUIRED)
  target_link_libraries(AsciiRain PRIVATE GLEW::GLEW opengl32)
  set_target_properties(AsciiRain PROPERTIES PREFIX "" SUFFIX ".dll")
else()
  find_package(GLEW REQUIRED)
  target_link_libraries(AsciiRain PRIVATE GLEW::GLEW GL)
endif()
