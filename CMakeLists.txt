cmake_minimum_required(VERSION 3.20)

project(anyClick VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Set Qt path explicitly to avoid system conflicts
if(APPLE)
  # Ensure we use the bundled Qt, not system Qt
  if(DEFINED CMAKE_PREFIX_PATH)
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew/opt/qt")
  else()
    set(CMAKE_PREFIX_PATH "/opt/homebrew/opt/qt")
  endif()
  
  # Set macOS-specific properties
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS deployment version")
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build architectures for macOS")
endif()

# Future options (placeholders)
option(ANYCLICK_BUILD_TESTS "Build tests" ON)
option(ANYCLICK_BUILD_UI "Build Qt UI" ON)

find_package(OpenSSL REQUIRED)
add_subdirectory(third_party/protobuf)

add_subdirectory(src)

if(ANYCLICK_BUILD_TESTS)
  enable_testing()
  # add_subdirectory(tests)  # to be enabled later
endif()
