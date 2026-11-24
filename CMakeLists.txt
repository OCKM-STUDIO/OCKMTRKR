cmake_minimum_required(VERSION 3.20)

# Match the previous hand-written build: macOS 13+, -O2, asserts left on.
set(CMAKE_OSX_DEPLOYMENT_TARGET 13.0 CACHE STRING "Minimum macOS version")
foreach(lang C CXX OBJCXX)
  set(CMAKE_${lang}_FLAGS_RELEASE "-O2" CACHE STRING "Release flags")
endforeach()

project(OCKMTRKR LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OBJCXX_STANDARD 17)
set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_EXTENSIONS OFF)

option(OCKM_CORE_TESTS "Build the platform-neutral core tests" ON)
option(OCKM_MAC "Build the macOS app and its tests" ${APPLE})
option(OCKM_HANDHELD "Build the SDL2 handheld front end" OFF)
option(OCKM_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
set(OCKM_APP_DIR "${CMAKE_SOURCE_DIR}/build/OCKM TRKR.app" CACHE PATH
    "Where to assemble the Mac app bundle (empty to skip)")

if(OCKM_MAC AND NOT APPLE)
  message(FATAL_ERROR "OCKM_MAC needs macOS.")
endif()
if(OCKM_HANDHELD)
  message(FATAL_ERROR "The handheld front end is not written yet (milestone 3 onwards).")
endif()

if(OCKM_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

enable_testing()
add_subdirectory(core)
if(OCKM_MAC)
  add_subdirectory(platform/mac)
endif()
