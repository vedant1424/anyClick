#include "factory.h"

#if defined(__APPLE__)
extern "C" anyclick::InputInject* anyclick_create_mac_input_inject();
#endif

namespace anyclick {

std::unique_ptr<InputInject> createInputInject() {
#if defined(__APPLE__)
  return std::unique_ptr<InputInject>(anyclick_create_mac_input_inject());
#elif defined(_WIN32)
  class WinInputInject; // NOLINT
  return std::unique_ptr<InputInject>(reinterpret_cast<InputInject*>(new WinInputInject()));
#else
  return nullptr;
#endif
}

}  // namespace anyclick


