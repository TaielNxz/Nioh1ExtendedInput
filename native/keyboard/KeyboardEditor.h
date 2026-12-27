#pragma once
#include "../support/HookInstallResult.h"
#include <cstdint>

namespace native {
using Capture = bool (*)(void*, uint32_t); // Consultar la elegibilidad de una entrada.
using Name = bool (*)(void*, uint32_t, wchar_t*, size_t); // Obtener el nombre de una tecla.
using AdditionalIndex = int (*)(void*, uint32_t); // Consultar su clasificación como modificadora.
struct InputFilterBinding {
    void* gate;
    void* accepted;
    void* rejected;
};
HookInstallResult install(const char* sha256, Capture capture, Name name, AdditionalIndex additional,
                          InputFilterBinding filter);
}
