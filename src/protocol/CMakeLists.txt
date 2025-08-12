cmake_minimum_required(VERSION 3.20)

add_library(anyclick_protocol STATIC
  gen/remote_input.pb.cc
)

target_include_directories(anyclick_protocol PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/gen
)

target_link_libraries(anyclick_protocol PUBLIC protobuf::libprotobuf)


