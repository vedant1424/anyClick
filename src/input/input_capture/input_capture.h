#pragma once
#include <functional>
#include "../input_event.h"

namespace anyclick {

class InputCapture {
 public:
  using MouseMoveCallback = std::function<void(const MouseMoveEvent&)>;
  using MouseButtonCallback = std::function<void(const MouseButtonEvent&)>;
  using KeyCallback = std::function<void(const KeyEvent&)>;

  virtual ~InputCapture() = default;
  virtual bool start() = 0;
  virtual void stop() = 0;
  virtual void onMouseMove(MouseMoveCallback cb) = 0;
  virtual void onMouseButton(MouseButtonCallback cb) = 0;
  virtual void onKey(KeyCallback cb) = 0;
};

}  // namespace anyclick


