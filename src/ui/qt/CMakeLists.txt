cmake_minimum_required(VERSION 3.20)

# Find Qt6 with explicit path to avoid system conflicts
find_package(Qt6 REQUIRED COMPONENTS Quick Qml Gui HINTS "${CMAKE_PREFIX_PATH}")
qt_policy(SET QTP0001 NEW)

# Ensure meta-object code is generated before QML module registration
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

qt_add_executable(anyclick_gui
  main.cpp
  device_list_model.cpp
  app_controller.cpp
  permissions_controller.mm
  paired_devices_model.cpp
  topology_model.cpp
  edge_switch_controller.cpp
)

qt_add_qml_module(anyclick_gui
  URI anyclick
  VERSION 1.0
  QML_FILES
    main.qml
  SOURCES
    device_list_model.h
    device_list_model.cpp
    app_controller.h
    app_controller.cpp
    permissions_controller.h
    permissions_controller.mm
    paired_devices_model.h
    paired_devices_model.cpp
    topology_model.h
    topology_model.cpp
    edge_switch_controller.h
    edge_switch_controller.cpp
)

target_include_directories(anyclick_gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../)

if(APPLE)
  target_sources(anyclick_gui PRIVATE ../../discovery/mdns_bonjour_mac.mm)
elseif(WIN32)
  target_sources(anyclick_gui PRIVATE ../../discovery/mdns_bonjour_win.cpp)
endif()
target_sources(anyclick_gui PRIVATE
  ../../discovery/service_discovery.h
  ../../network/tcp_channel.cpp
  ../../network/udp_channel.cpp
  ../../network/tcp_server.cpp
  ../../network/udp_server.cpp
  ../../session/session_manager.cpp
  ../../session/pairing.cpp
  ../../session/crypto.cpp
  ../../session/paired_store.cpp
)

target_link_libraries(anyclick_gui PRIVATE
  anyclick_protocol
  libprotobuf
  Qt6::Quick Qt6::Qml Qt6::Gui
  OpenSSL::SSL OpenSSL::Crypto
)

# Configure the application bundle for macOS
if(APPLE)
  set_target_properties(anyclick_gui PROPERTIES
    MACOSX_BUNDLE TRUE
    OUTPUT_NAME "anyClick"
  )
  
  # Check if this is a dev build
  if(DEFINED ANYCLICK_DEV_BUILD AND ANYCLICK_DEV_BUILD)
    message(STATUS "Development build: Using system Qt (no bundling)")
    # For dev builds, use system Qt directly - no rpath changes
    set_target_properties(anyclick_gui PROPERTIES
      MACOSX_RPATH FALSE
      SKIP_BUILD_RPATH TRUE
    )
  else()
    message(STATUS "Production build: Bundling Qt frameworks")
    # For production builds, bundle Qt properly
    set_target_properties(anyclick_gui PROPERTIES
      MACOSX_RPATH TRUE
      INSTALL_RPATH "@executable_path/../Frameworks"
      SKIP_BUILD_RPATH FALSE
      BUILD_WITH_INSTALL_RPATH TRUE
      INSTALL_RPATH_USE_LINK_PATH TRUE
    )
    
    # Set Qt plugin path to avoid conflicts
    set(QT_QPA_PLATFORM_PLUGIN_PATH "@executable_path/../PlugIns/platforms")
  endif()
  
  target_link_libraries(anyclick_gui PRIVATE "-framework Cocoa" "-framework ApplicationServices")
  find_library(DNSSD_LIBRARY NAMES dns_sd)
  if(DNSSD_LIBRARY)
    target_link_libraries(anyclick_gui PRIVATE ${DNSSD_LIBRARY})
  endif()
endif()



