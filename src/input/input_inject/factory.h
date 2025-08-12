#pragma once
#include <memory>
#include "input_inject.h"

namespace anyclick {

std::unique_ptr<InputInject> createInputInject();

}  // namespace anyclick


