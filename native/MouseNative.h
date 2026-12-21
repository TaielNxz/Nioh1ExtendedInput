#pragma once

#include <cstdint>

namespace native {
// Requires the verified Nioh build and the initialized native keyboard hooks.
// Failure leaves the mouse extension inactive.
bool installMouse(const unsigned char* gameBase);
}
