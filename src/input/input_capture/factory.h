#pragma once
#include <memory>
#include "input_capture.h"

namespace anyclick {

std::unique_ptr<InputCapture> createInputCapture();

}  // namespace anyclick


