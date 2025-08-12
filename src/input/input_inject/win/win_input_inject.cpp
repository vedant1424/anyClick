#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include "../input_inject.h"

namespace anyclick {

class WinInputInject : public InputInject {
 public:
  bool moveMouseAbsolute(int x, int y) override {
    INPUT in{}; in.type = INPUT_MOUSE; in.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
    in.mi.dx = static_cast<LONG>(x * (65535.0 / GetSystemMetrics(SM_CXSCREEN)));
    in.mi.dy = static_cast<LONG>(y * (65535.0 / GetSystemMetrics(SM_CYSCREEN)));
    return SendInput(1, &in, sizeof(INPUT)) == 1;
  }
  bool moveMouseRelative(int dx, int dy) override {
    INPUT in{}; in.type = INPUT_MOUSE; in.mi.dwFlags = MOUSEEVENTF_MOVE; in.mi.dx = dx; in.mi.dy = dy;
    return SendInput(1, &in, sizeof(INPUT)) == 1;
  }
  bool mouseButton(MouseButton button, bool down) override {
    INPUT in{}; in.type = INPUT_MOUSE;
    switch (button) {
      case MouseButton::Left: in.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP; break;
      case MouseButton::Right: in.mi.dwFlags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP; break;
      default: in.mi.dwFlags = down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP; break;
    }
    return SendInput(1, &in, sizeof(INPUT)) == 1;
  }
  bool key(const KeyEvent& ev) override {
    INPUT in{}; in.type = INPUT_KEYBOARD; in.ki.wScan = static_cast<WORD>(ev.scancode); in.ki.dwFlags = KEYEVENTF_SCANCODE | (ev.isDown ? 0 : KEYEVENTF_KEYUP);
    return SendInput(1, &in, sizeof(INPUT)) == 1;
  }
};

}  // namespace anyclick

#endif


