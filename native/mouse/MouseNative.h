#pragma once

#include "../support/HookInstallResult.h"

namespace native {
// Installation runs once per process. A failed attempt leaves the extension inactive.
HookInstallResult installMouse(const unsigned char* gameBase);
}
