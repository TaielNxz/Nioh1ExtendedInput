#pragma once

#include <cstdint>

namespace native::mouse_detail {
bool ready();

extern void* originalDown;
extern void* originalPressed;
extern void* originalReleased;
extern void* originalActivity;

bool down(const void* object, std::uint32_t selector);
bool pressed(const void* object, std::uint32_t selector);
bool released(const void* object, std::uint32_t selector);
bool activity(const void* object);
}


/*
 * Notas:
 * "native" es el namespace principal de la integración nativa.
 * "mouse_detail" es un namespace anidado dentro de "native".
 *
 *  ready() se implementa en MouseNative.cpp.
 *  Las consultas de estado y actividad se implementan en MouseState.cpp.
 *
 *  MouseNative.h -> Interfaz Pública del componente nativo del mouse.
 *  MouseNativeInternal.h -> Interfaz Interna del componente nativo del mouse.
 */
