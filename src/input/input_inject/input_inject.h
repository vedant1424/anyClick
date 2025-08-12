#pragma once
#include "../input_event.h"

namespace anyclick {

class InputInject {
 public:
  virtual ~InputInject() = default;
  virtual bool moveMouseAbsolute(int x, int y) = 0;
  virtual bool moveMouseRelative(int dx, int dy) = 0;
  virtual bool mouseButton(MouseButton button, bool down) = 0;
  virtual bool key(const KeyEvent& ev) = 0;
};

}  // namespace anyclick


