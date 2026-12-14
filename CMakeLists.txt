cmake_minimum_required(VERSION 3.21)
project(XZHVI LANGUAGES CXX)

if(NOT WIN32)
  message(FATAL_ERROR "XZH VI currently targets Windows x64.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "ViceHook plugins are x64 only.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(VICEHOOK_SDK "${CMAKE_SOURCE_DIR}/SDK" CACHE PATH "ViceHook SDK directory containing inc/ and lib/")

if(NOT EXISTS "${VICEHOOK_SDK}/inc/main.h")
  message(FATAL_ERROR "ViceHook SDK header not found: ${VICEHOOK_SDK}/inc/main.h")
endif()
if(NOT EXISTS "${VICEHOOK_SDK}/lib/ViceHook.lib")
  message(FATAL_ERROR "ViceHook import library not found: ${VICEHOOK_SDK}/lib/ViceHook.lib")
endif()

add_library(XZHVI SHARED src/plugin.cpp src/net.cpp)
set_target_properties(XZHVI PROPERTIES PREFIX "" SUFFIX ".asi")
target_include_directories(XZHVI PRIVATE "${VICEHOOK_SDK}/inc")
target_link_libraries(XZHVI PRIVATE "${VICEHOOK_SDK}/lib/ViceHook.lib" ws2_32)
target_compile_definitions(XZHVI PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(XZHVI PRIVATE /W4 /WX /utf-8)
