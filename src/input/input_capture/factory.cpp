#include "factory.h"

#if defined(__APPLE__)
extern "C" anyclick::InputCapture* anyclick_create_mac_input_capture();
#endif

namespace anyclick {

std::unique_ptr<InputCapture> createInputCapture() {
#if defined(__APPLE__)
  return std::unique_ptr<InputCapture>(anyclick_create_mac_input_capture());
#elif defined(_WIN32)
  // WinInputCapture class is defined in cpp; forward declare here.
  class WinInputCapture; // NOLINT
  return std::unique_ptr<InputCapture>(reinterpret_cast<InputCapture*>(new WinInputCapture()));
#else
  return nullptr;
#endif
}

}  // namespace anyclick


