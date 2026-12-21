#pragma once
#include <cstdint>

namespace native {
using Capture = bool (*)(void*, uint32_t); // Consultar la elegibilidad de una entrada.
using Name = bool (*)(void*, uint32_t, wchar_t*, size_t); // Obtener el nombre de una tecla.
using AdditionalIndex = int (*)(void*, uint32_t); // Consultar su clasificación como modificadora.
bool install(const char* sha256, Capture capture, Name name, AdditionalIndex additional);
}
