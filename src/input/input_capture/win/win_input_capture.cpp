#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include "../input_capture.h"

namespace anyclick {

static HHOOK g_mouseHook = nullptr;
static HHOOK g_keyHook = nullptr;

class WinInputCapture : public InputCapture {
 public:
  bool start() override {
    g_mouseHook = SetWindowsHookExW(WH_MOUSE_LL, &WinInputCapture::MouseProc, GetModuleHandleW(NULL), 0);
    g_keyHook = SetWindowsHookExW(WH_KEYBOARD_LL, &WinInputCapture::KeyProc, GetModuleHandleW(NULL), 0);
    return g_mouseHook && g_keyHook;
  }
  void stop() override {
    if (g_mouseHook) { UnhookWindowsHookEx(g_mouseHook); g_mouseHook = nullptr; }
    if (g_keyHook) { UnhookWindowsHookEx(g_keyHook); g_keyHook = nullptr; }
  }
  void onMouseMove(MouseMoveCallback cb) override { mouseMoveCb_ = std::move(cb); }
  void onMouseButton(MouseButtonCallback cb) override { mouseBtnCb_ = std::move(cb); }
  void onKey(KeyCallback cb) override { keyCb_ = std::move(cb); }

 private:
  static LRESULT CALLBACK MouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
      auto* info = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);
      if (info) {
        switch (wParam) {
          case WM_MOUSEMOVE: if (instance_ && instance_->mouseMoveCb_) { MouseMoveEvent e{}; e.isAbsolute=true; e.x=info->pt.x; e.y=info->pt.y; instance_->mouseMoveCb_(e);} break;
          case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_MBUTTONDOWN: case WM_MBUTTONUP:
            if (instance_ && instance_->mouseBtnCb_) {
              MouseButtonEvent e{};
              if (wParam==WM_LBUTTONDOWN||wParam==WM_LBUTTONUP) e.button=MouseButton::Left; else if (wParam==WM_RBUTTONDOWN||wParam==WM_RBUTTONUP) e.button=MouseButton::Right; else e.button=MouseButton::Middle;
              e.isDown = (wParam==WM_LBUTTONDOWN||wParam==WM_RBUTTONDOWN||wParam==WM_MBUTTONDOWN);
              instance_->mouseBtnCb_(e);
            }
            break;
          default: break;
        }
      }
    }
    return CallNextHookEx(g_mouseHook, nCode, wParam, lParam);
  }

  static LRESULT CALLBACK KeyProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
      auto* info = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
      if (info && instance_ && instance_->keyCb_) {
        KeyEvent e{}; e.scancode = info->scanCode; e.isDown = (wParam==WM_KEYDOWN||wParam==WM_SYSKEYDOWN);
        instance_->keyCb_(e);
      }
    }
    return CallNextHookEx(g_keyHook, nCode, wParam, lParam);
  }

  inline static WinInputCapture* instance_ = nullptr;
  MouseMoveCallback mouseMoveCb_;
  MouseButtonCallback mouseBtnCb_;
  KeyCallback keyCb_;
};

}  // namespace anyclick

#endif


