#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "MouseNativeInternal.h"
#include "MouseInput.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>

namespace native::mouse_detail {

void* originalDown{};
void* originalPressed{};
void* originalReleased{};
void* originalActivity{};

namespace {

constexpr std::size_t CurrentButtonsOffset = 0x434;
constexpr std::size_t PreviousButtonsOffset = 0x448;

/* Alias de tipos que representan punteros a funciones.
 * Query representa una función que:
 * - Recibe un objeto.
 * - Recibe un selector.
 * - Devuelve un booleano.
 * Activity representa una función que:
 * - Recibe un objeto.
 * - Devuelve un booleano.
 */
using Query = bool (*)(const void*, std::uint32_t);
using Activity = bool (*)(const void*);


/*
 * Verifica si la ventana actual está en foco.
 * @return true si la ventana está en foco, false en caso contrario.
 *
 * 1. GetForegroundWindow() obtiene la ventana en primer plano.
 * 2. GetWindowThreadProcessId() obtiene el identificador del proceso propietario de esa ventana.
 * 3. GetCurrentProcessId() obtiene el identificador del proceso actual.
 * 4. Compara ambos identificadores.
 *
 * El objetivo es evitar que los botones adicionales generen acciones en Nioh mientras estás utilizando otra aplicación.)
 */
[[nodiscard]] bool focused() {
    DWORD owner = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &owner);
    return owner == GetCurrentProcessId();
}


/*
 * Obtiene el estado de un botón lateral del mouse (X1 o X2) a través del canal lateral.
 */
[[nodiscard]] std::optional<mouse::ButtonState> sideState(const void* object, std::uint32_t selector) {
    /* Verifica si los parámetros son válidos. */
    if (!object ||
        !mouse::findExtension(selector) ||
        !focused())
        return std::nullopt;

    /* Copia el estado actual y previo de los botones del mouse. */
    mouse::MouseButtons current{};
    mouse::MouseButtons previous{};
    const auto* bytes = static_cast<const unsigned char*>(object);
    std::memcpy(current.data(), bytes + CurrentButtonsOffset, current.size());
    std::memcpy(previous.data(), bytes + PreviousButtonsOffset, previous.size());

    /* Delega la interpretación de los datos a extensionState(), implementada en MouseInput.h. */
    return mouse::extensionState(selector, current, previous);
}


/*
 * Funcion que sirve para consultar el estado de un botón del mouse.
 * Sirve para seleccionar entre el comportamiento original del juego y el comportamiento modificado por la extensión.
 *
 * ¿El mod está activo y el selector es adicional?
 *    SI -> sideState()
 *    NO -> Función original del juego.
 */
bool query(
    const void* object,                  // Objeto del mouse
    std::uint32_t selector,              // Boton que se desea consultar
    void* original,                      // Puntero a la función original del juego
    bool mouse::ButtonState::* member    // Campo de la estructura ButtonState que se desea consultar (down, pressed o released)
) {
    if (!ready() || selector < mouse::OriginalSelectorCount)
        return reinterpret_cast<Query>(original)(object, selector);
    const auto state = sideState(object, selector);
    return state && ((*state).*member);
}

} // End anonymous namespace


/*
* Funciones que reemplazan a las funciones originales del juego.
* Estas funciones son llamadas cuando se activa un hook.
* Delegan a query() para decidir si se debe llamar a la función original o no.
*/
bool down(const void* object, std::uint32_t selector) {
    return query(object, selector, originalDown, &mouse::ButtonState::down);
}

bool pressed(const void* object, std::uint32_t selector) {
    return query(object, selector, originalPressed, &mouse::ButtonState::pressed);
}

bool released(const void* object, std::uint32_t selector) {
    return query(object, selector, originalReleased, &mouse::ButtonState::released);
}


/* Funcion que determina si existe actividad en el mouse.
 * la actividad puede provenir de la función original del juego o de los botones laterales del mouse (X1 y X2).
 */
bool activity(const void* object) {
    if (reinterpret_cast<Activity>(originalActivity)(object)) return true;
    if (!ready()) return false;
    const auto x1 = sideState(object, mouse::XButton1);
    const auto x2 = sideState(object, mouse::XButton2);
    return (x1 && x1->pressed) || (x2 && x2->pressed);
}

} // End namespace native::mouse_detail
