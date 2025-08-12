#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#include "../input_inject.h"

namespace anyclick {

class MacInputInject : public InputInject {
 public:
  bool moveMouseAbsolute(int x, int y) override {
    CGPoint pt = CGPointMake(x, y);
    CGEventRef move = CGEventCreateMouseEvent(NULL, kCGEventMouseMoved, pt, kCGMouseButtonLeft);
    if (!move) return false;
    CGEventPost(kCGHIDEventTap, move);
    CFRelease(move);
    return true;
  }

  bool moveMouseRelative(int dx, int dy) override {
    CGEventRef move = CGEventCreate(NULL);
    if (!move) return false;
    CGPoint loc = CGEventGetLocation(move);
    CFRelease(move);
    return moveMouseAbsolute(static_cast<int>(loc.x) + dx, static_cast<int>(loc.y) + dy);
  }

  bool mouseButton(MouseButton button, bool down) override {
    CGEventType type;
    CGMouseButton btn;
    switch (button) {
      case MouseButton::Left: btn = kCGMouseButtonLeft; type = down ? kCGEventLeftMouseDown : kCGEventLeftMouseUp; break;
      case MouseButton::Right: btn = kCGMouseButtonRight; type = down ? kCGEventRightMouseDown : kCGEventRightMouseUp; break;
      default: btn = kCGMouseButtonCenter; type = down ? kCGEventOtherMouseDown : kCGEventOtherMouseUp; break;
    }
    CGEventRef ev = CGEventCreateMouseEvent(NULL, type, CGEventGetLocation(CGEventCreate(NULL)), btn);
    if (!ev) return false;
    CGEventPost(kCGHIDEventTap, ev);
    CFRelease(ev);
    return true;
  }

  bool key(const KeyEvent& ev) override {
    CGKeyCode keycode = static_cast<CGKeyCode>(ev.scancode);
    CGEventRef ke = CGEventCreateKeyboardEvent(NULL, keycode, ev.isDown);
    if (!ke) return false;
    CGEventPost(kCGHIDEventTap, ke);
    CFRelease(ke);
    return true;
  }
};

}  // namespace anyclick

extern "C" anyclick::InputInject* anyclick_create_mac_input_inject() {
  return new anyclick::MacInputInject();
}


