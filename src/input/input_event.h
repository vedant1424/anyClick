#pragma once
#include <cstdint>

namespace anyclick {

enum class MouseButton {
  Left,
  Right,
  Middle,
};

struct MouseMoveEvent {
  bool isAbsolute = false;
  int32_t x = 0;
  int32_t y = 0;
  int32_t dx = 0;
  int32_t dy = 0;
  std::uint64_t timestampNs = 0;
};

struct MouseButtonEvent {
  MouseButton button = MouseButton::Left;
  bool isDown = false;
  std::uint64_t timestampNs = 0;
};

struct KeyEvent {
  std::uint32_t scancode = 0; // platform-defined for now
  bool isDown = false;
  std::uint32_t modifiers = 0;
  std::uint64_t timestampNs = 0;
};

}  // namespace anyclick


