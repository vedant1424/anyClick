#include "permissions_controller.h"

#ifdef __APPLE__
#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#endif

namespace anyclick {

PermissionsController::PermissionsController(QObject* parent) : QObject(parent) {
  refresh();
}

void PermissionsController::refresh() {
#ifdef __APPLE__
  Boolean trusted = AXIsProcessTrusted();
  accessibilityGranted = trusted;
#else
  accessibilityGranted = true;
#endif
  emit accessibilityChanged();
}

void PermissionsController::openAccessibilitySettings() {
#ifdef __APPLE__
  NSURL* url = [NSURL URLWithString:@"x-apple.systempreferences:com.apple.preference.security?Privacy_Accessibility"];
  [[NSWorkspace sharedWorkspace] openURL:url];
#endif
}

}  // namespace anyclick



