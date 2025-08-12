#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#include "../input_capture.h"

namespace anyclick {

class MacInputCapture : public InputCapture {
 public:
  MacInputCapture() = default;
  ~MacInputCapture() override { stop(); }

  bool start() override {
    if (!AXIsProcessTrustedWithOptions((CFDictionaryRef)@{(__bridge NSString*)kAXTrustedCheckOptionPrompt: @YES})) {
      // User will be prompted to grant accessibility. Capture won't work until granted.
    }
    CGEventMask mask = CGEventMaskBit(kCGEventMouseMoved) |
                       CGEventMaskBit(kCGEventLeftMouseDown) |
                       CGEventMaskBit(kCGEventLeftMouseUp) |
                       CGEventMaskBit(kCGEventRightMouseDown) |
                       CGEventMaskBit(kCGEventRightMouseUp) |
                       CGEventMaskBit(kCGEventOtherMouseDown) |
                       CGEventMaskBit(kCGEventOtherMouseUp) |
                       CGEventMaskBit(kCGEventKeyDown) |
                       CGEventMaskBit(kCGEventKeyUp);
    tap_ = CGEventTapCreate(kCGSessionEventTap,
                            kCGHeadInsertEventTap,
                            kCGEventTapOptionListenOnly,
                            mask,
                            &MacInputCapture::TapCallback,
                            this);
    if (!tap_) return false;
    runLoopSource_ = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, tap_, 0);
    CFRunLoopAddSource(CFRunLoopGetCurrent(), runLoopSource_, kCFRunLoopCommonModes);
    CGEventTapEnable(tap_, true);
    return true;
  }

  void stop() override {
    if (tap_) {
      CGEventTapEnable(tap_, false);
      if (runLoopSource_) {
        CFRunLoopRemoveSource(CFRunLoopGetCurrent(), runLoopSource_, kCFRunLoopCommonModes);
        CFRelease(runLoopSource_);
        runLoopSource_ = nullptr;
      }
      CFRelease(tap_);
      tap_ = nullptr;
    }
  }

  void onMouseMove(MouseMoveCallback cb) override { mouseMoveCb_ = std::move(cb); }
  void onMouseButton(MouseButtonCallback cb) override { mouseBtnCb_ = std::move(cb); }
  void onKey(KeyCallback cb) override { keyCb_ = std::move(cb); }

 private:
  static CGEventRef TapCallback(CGEventTapProxy /*proxy*/, CGEventType type, CGEventRef event, void* refcon) {
    auto* self = static_cast<MacInputCapture*>(refcon);
    if (!self) return event;
    switch (type) {
      case kCGEventMouseMoved: {
        if (self->mouseMoveCb_) {
          CGPoint loc = CGEventGetLocation(event);
          MouseMoveEvent e{};
          e.isAbsolute = true;
          e.x = static_cast<int32_t>(loc.x);
          e.y = static_cast<int32_t>(loc.y);
          self->mouseMoveCb_(e);
        }
        break;
      }
      case kCGEventLeftMouseDown:
      case kCGEventLeftMouseUp:
      case kCGEventRightMouseDown:
      case kCGEventRightMouseUp:
      case kCGEventOtherMouseDown:
      case kCGEventOtherMouseUp: {
        if (self->mouseBtnCb_) {
          MouseButtonEvent e{};
          switch (type) {
            case kCGEventLeftMouseDown: e.button = MouseButton::Left; e.isDown = true; break;
            case kCGEventLeftMouseUp: e.button = MouseButton::Left; e.isDown = false; break;
            case kCGEventRightMouseDown: e.button = MouseButton::Right; e.isDown = true; break;
            case kCGEventRightMouseUp: e.button = MouseButton::Right; e.isDown = false; break;
            default: e.button = MouseButton::Middle; e.isDown = (type == kCGEventOtherMouseDown); break;
          }
          self->mouseBtnCb_(e);
        }
        break;
      }
      case kCGEventKeyDown:
      case kCGEventKeyUp: {
        if (self->keyCb_) {
          KeyEvent e{};
          // Quartz does not give hardware scancodes directly; use keycode as proxy.
          e.scancode = static_cast<std::uint32_t>(CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode));
          e.isDown = (type == kCGEventKeyDown);
          self->keyCb_(e);
        }
        break;
      }
      default: break;
    }
    return event;
  }

  CFMachPortRef tap_ = nullptr;
  CFRunLoopSourceRef runLoopSource_ = nullptr;
  MouseMoveCallback mouseMoveCb_;
  MouseButtonCallback mouseBtnCb_;
  KeyCallback keyCb_;
};

}  // namespace anyclick

extern "C" anyclick::InputCapture* anyclick_create_mac_input_capture() {
  return new anyclick::MacInputCapture();
}


