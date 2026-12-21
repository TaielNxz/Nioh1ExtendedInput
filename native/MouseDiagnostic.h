#pragma once

#include <windows.h>

namespace native {
// Called by the pinned initialization worker after the game identity and
// existing keyboard integration have both been verified.
void runMouseDiagnostic(HMODULE self, const BYTE* gameBase);
}
