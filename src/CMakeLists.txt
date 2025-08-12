cmake_minimum_required(VERSION 3.20)

# Minimal starter executable; modules (protocol, network, session, input, ui) will come later
add_subdirectory(protocol)
add_subdirectory(ui/qt)

add_executable(anyclick
  app/main.cpp
  network/tcp_channel.cpp
  network/udp_channel.cpp
  network/tcp_server.cpp
  network/udp_server.cpp
  input/input_capture/factory.cpp
  input/input_inject/factory.cpp
  session/session_manager.cpp
  session/pairing.cpp
  session/crypto.cpp
  session/paired_store.cpp
  discovery/service_discovery.h
)

target_compile_features(anyclick PRIVATE cxx_std_20)

# On Windows, prefer highest warning level; on others, use -Wall -Wextra
if(MSVC)
  target_compile_options(anyclick PRIVATE /W4)
else()
  target_compile_options(anyclick PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(anyclick PROPERTIES OUTPUT_NAME "anyclick")

target_include_directories(anyclick PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(anyclick PRIVATE
  anyclick_protocol
  libprotobuf
  OpenSSL::SSL OpenSSL::Crypto
)

# Platform sources for discovery and input
if(APPLE)
  target_sources(anyclick PRIVATE
    discovery/mdns_bonjour_mac.mm
    input/input_capture/mac/mac_input_capture.mm
    input/input_inject/mac/mac_input_inject.mm
  )
  target_link_libraries(anyclick PRIVATE "-framework Cocoa" "-framework ApplicationServices")
  find_library(DNSSD_LIBRARY NAMES dns_sd)
  if(DNSSD_LIBRARY)
    target_link_libraries(anyclick PRIVATE ${DNSSD_LIBRARY})
  endif()
elseif(WIN32)
  target_sources(anyclick PRIVATE
    discovery/mdns_bonjour_win.cpp
    input/input_capture/win/win_input_capture.cpp
    input/input_inject/win/win_input_inject.cpp
  )
endif()
