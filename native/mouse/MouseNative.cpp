// ========================================
// Imports
// ========================================

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <MinHook.h>
#include "MouseNative.h"
#include "MouseNativeInternal.h"
#include "MouseInput.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

// ========================================
// Constants and shared symbols
// ========================================

namespace {
constexpr std::size_t LabelCapacity = 32;
std::atomic_flag installationClaimed = ATOMIC_FLAG_INIT;
}

extern "C" {

// MouseNativeReady indica si la integración está activa.
// - 0 significa que las modificaciones todavía deben seguir el comportamiento original.
// - 1 significa que la extensión del mouse está habilitada.
alignas(4) volatile LONG MouseNativeReady = 0;

// Punteros a direcciones de memoria de funciones originales
// ej:
// - MouseCaptureOriginal apunta a la función original de captura de mouse antes de que se aplique el hook.
// - MouseCaptureNext indica dónde continuar una iteración.
// - MouseCaptureDone indica dónde continuar cuando termina el recorrido.
void* MouseCaptureOriginal = nullptr;
void* MouseCaptureNext = nullptr;
void* MouseCaptureDone = nullptr;
void* MousePriorityInitOriginal = nullptr;
void* MousePriorityInitDone = nullptr;
void* MousePriorityMarkOriginal = nullptr;
void* MousePriorityMarkValid = nullptr;
void* MousePriorityMarkSkip = nullptr;
void* MousePriorityCheckOriginal = nullptr;
void* MousePriorityCheckValid = nullptr;
void* MousePriorityCheckSkip = nullptr;
void* MousePriorityOriginal = nullptr;
void* MouseLabelHelperOriginal = nullptr;
void* MouseLabelHelperDone = nullptr;
void* MouseLabelHelperInvalid = nullptr;
void* MouseLabelCaptureOriginal = nullptr;
void* MouseLabelCaptureDone = nullptr;
void* MouseLabelRowOriginal = nullptr;
void* MouseLabelRowDone = nullptr;
wchar_t MouseLabelX1[LabelCapacity]{};
wchar_t MouseLabelX2[LabelCapacity]{};
wchar_t MouseLabelEmpty[1]{};
void MouseCaptureGate();
void MousePriorityInitGate();
void MousePriorityMarkGate();
void MousePriorityCheckGate();
void MouseLabelHelperGate();
void MouseLabelCaptureGate();
void MouseLabelRowGate();
}

namespace native {

// ========================================
// Activation state
// ========================================

/* Consulta el estado de MouseNativeReady de forma Atomica */
bool mouse_detail::ready() {
    return InterlockedCompareExchange(&MouseNativeReady, 0, 0) != 0;
}

// ========================================
// Priority processing
// ========================================

namespace {

static_assert(mouse::OriginalSelectorCount == 9
           && mouse::XButton1 == 9
           && mouse::XButton2 == 10
           && mouse::SelectorCount == 11
);


/*
 * ¿Que hace esta clase?
 *    mantiene una copia del estado de activación durante una pasada del procesamiento de prioridades.
 * ¿Que evita?
 *    Evita que diferentes partes del código trabajen con diferentes estados de activación durante la misma pasada de procesamiento.
 *    Imaginá que Nioh está procesando sus entradas y el mod se activa justo en medio de ese procesamiento.
 *    Sin esta protección, una parte del recorrido podría trabajar con 9 selectores y otra con 11.
 * Su funcionamiento es el siguiente:
 *    1. Guarda el estado anterior.
 *    2. Establece el estado que se utilizará durante la pasada.
 *    3. Cuando termina su ámbito de ejecución, restaura el estado anterior.
 */
thread_local bool priorityPassReady = false; // cada hilo tiene su propia copia de la variable (su propio estado de activación)
class PriorityPassScope {
public:
    explicit PriorityPassScope(bool active) noexcept : previous_(priorityPassReady) {
        priorityPassReady = active;
    }

    ~PriorityPassScope() {
        priorityPassReady = previous_;
    }

    PriorityPassScope(const PriorityPassScope&) = delete;
    PriorityPassScope& operator=(const PriorityPassScope&) = delete;
    PriorityPassScope(PriorityPassScope&&) = delete;
    PriorityPassScope& operator=(PriorityPassScope&&) = delete;

private:
    const bool previous_;
};

} // End anonymous namespace

extern "C" bool MousePriorityPassReady() noexcept {
    return priorityPassReady;
}

/*
 * Función que se llama para desviar la ejecución a la función de prioridad del mouse.
 * Esta función envuelve la llamada original del juego.
 *     Primero guarda si la extensión estaba activa al comenzar la pasada.
 *     Después ejecuta la función original.
 *     Cuando termina, scope se destruye automáticamente y restaura el estado anterior.
 */
extern "C" std::uintptr_t MousePriorityDispatch(void* context, std::uintptr_t argument, void* output) {
    using Priority = std::uintptr_t (*)(void*, std::uintptr_t, void*);
    const PriorityPassScope scope{mouse_detail::ready()};
    return reinterpret_cast<Priority>(MousePriorityOriginal)(context, argument, output);
}

// ========================================
// Label management
// ========================================

namespace {

/*
 * Esta función busca el nombre asociado a un selector.
 * Por ejemplo, si recibe el selector 9, encuentra "Mouse X1".
 */
template<std::size_t N>
[[nodiscard]] bool copyLabel(wchar_t (&output)[N], std::uint32_t selector) {
    // Buscar selector
    const auto* definition = mouse::findExtension(selector);
    if (!definition || definition->label.empty() || definition->label.size() >= N) return false;
    // Convertir caracteres a wchar_t y copiar al buffer de salida
    std::transform(
        definition->label.begin(),
        definition->label.end(),
        output,
        [](char character) { return static_cast<wchar_t>(character); }
    );
    // Agrega un "\0" al final para indicar el final de la cadena
    output[definition->label.size()] = L'\0';
    return true;
}


// ========================================
// Compatibility validation
// ========================================

/*
 * Signature es una estructura que representa una firma de bytes que se espera encontrar en una dirección específica del ejecutable.
 * Ej:
 * {
 *   0xE650D0,                                                       <-- Relative Virtual Address, dirección relativa al inicio del ejecutable.
 *   "\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xec\x20"  <-- Secuencia de bytes que se espera encontrar allí.
 * }
 * El mod espera encontrar esos bytes en la dirección relativa 0xE650D0.
 * Esto se hace como medida de seguridad.
 * Si el mod intentara intervenir una dirección cuyo contenido es diferente por algun motivo, podria provocar un fallo.
 */
struct Signature {
    std::uintptr_t rva;
    std::string_view bytes;
};
using namespace std::string_view_literals;
constexpr Signature signatures[] = {
    {0xE650D0, "\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xec\x20"sv},
    {0xE65430, "\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x63\xfa"sv},
    {0xE65570, "\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x63\xfa"sv},
    {0xE65700, "\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x63\xfa"sv},
    {0xBCE978, "\x83\xff\x04\x72\x1b\x8b\xd7\x48\x8b\xce\xe8\x79\x6d\x29\x00\x84"sv},
    {0xBCE998, "\xff\xc7\x83\xff\x09\x72\xd9\x44\x38\x3d\x32\x6d\xf7\x00\x74\x3c\x41"sv},
    {0xE68670, "\x40\x53\x57\x41\x55\x41\x57\x48\x83\xec\x58\x48\x8b\x05\x16\xf9\x98\x00\x48\x33\xc4\x48\x89\x44\x24\x38"sv},
    {0xE68751, "\x48\xb8\x01\x01\x01\x01\x01\x01\x01\x01\x41\xbe\x03\x00\x00\x00\x48\x89\x44\x24\x28\x88\x44\x24\x30\x66\x0f\x1f\x44\x00\x00\x41\x8b\xd6"sv},
    {0xE68803, "\x48\x83\xfd\x09\x0f\x83\x9b\x02\x00\x00\x44\x8b\xc7\xc6\x44\x2c\x28\x00\x41\x8b\xd6\x49\x8b\xcf\xe8"sv},
    {0xE688CD, "\xff\xc7\x41\x3b\xfc\x0f\x82\xb8\xfe\xff\xff\x41"sv},
    {0xE6893A, "\x83\xfe\xff\x0f\x84\xfb\x00\x00\x00\x80\x7c\x34\x28\x00\x0f\x84\xf0\x00\x00\x00\x44"sv},
    {0xE68A3E, "\xff\xc7\x3b\xfd\x0f\x82\xc8\xfe\xff\xff\x41\xff"sv},
    {0xBCA925, "\x32\xc0\x48\x8b\x5c\x24\x30\x48\x83\xc4\x20\x5f\xc3"sv},
    {0xBCA932, "\x48\x63\xc2\x48\x8d\x0d\x74\x8c\x69\x00\x8b\x14\x81\x48\x8b\x0d\xe2\x4a\xcd\x00\xe8\x75\xdc\x26\x00\x4c\x8b\xc8\x4c\x8d\x05\xd3\x68\x5e\x00\x48\x8b"sv},
    // Verify the authoritative selector loads in both inline name paths.
    {0xBCE9E4, "\x48\x63\xbb\x38\x01\x00\x00\x4c\x8d\x25\x0e\x16\x43\xff"sv},
    {0xBCEA3F, "\x41\x8b\x94\xbc\xb0\x35\x26\x01\x48\x8b\x0d\xda\x09\xcd\x00\xe8\x6d\x9b\x26\x00\x4c\x8b\xc8\x4c\x8d\x05\xcb\x27\x5e\x00\xba\x80\x00\x00\x00"sv},
    {0xBCF604, "\x48\x8d\x42\x0c\x48\x6b\xc8\x1c\x48\x6b\xc2\x1c\x4e\x63\x0c\x29\x42\x8b\xbc\x28\x54\x01\x00\x00"sv},
    {0xBCF62E, "\x42\x8b\x94\x89\xb0\x35\x26\x01\x48\x8b\x0d\xeb\xfd\xcc\x00\xe8\x7e\x8f\x26\x00\x4c\x8b\xc8\x4c\x8d\x05\xdc\x1b\x5e\x00\xba\x80\x00\x00\x00"sv}
};


/*
 * Verifica si la firma de bytes coincide con el contenido en la dirección base + rva.
 * Calcula la direccion a verificar y luego realiza las siguientes comprobaciones:
 *   1. Verifica que la dirección esté dentro de una región de memoria comprometida.
 *   2. Verifica que la región de memoria tenga permisos de ejecución.
 *   3. Verifica que la dirección + tamaño de bytes no exceda el final de la región de memoria.
 * Finalmente, compara los bytes en la dirección con los bytes esperados de la firma.
*/
bool matches(const unsigned char* base, const Signature& signature) {
    // Calcular direccion a verificar
    const auto* address = base + signature.rva;
    // Obtener y Verificar la información de la página de memoria
    MEMORY_BASIC_INFORMATION page{};
    return VirtualQuery(address, &page, sizeof page)
            && page.State == MEM_COMMIT
            && (page.Protect == PAGE_EXECUTE_READ || page.Protect == PAGE_EXECUTE_READWRITE || page.Protect == PAGE_EXECUTE_WRITECOPY)
            && address + signature.bytes.size() <= static_cast<const unsigned char*>(page.BaseAddress) + page.RegionSize
            && std::memcmp(
                address,
                signature.bytes.data(),
                signature.bytes.size()
               ) == 0;
}


// ========================================
// Hook management
// ========================================

/*
 * Usamos un Hoock para desviar la ejecucion hacia una funcion del mod.
 * Cada hook tiene tres componentes:
 *   1. rva: La dirección relativa al inicio del ejecutable donde se aplicará el hook.
 *   2. detour: La función a la que se desviará la ejecución cuando se active el hook.
 *   3. original: Un puntero a un puntero que almacenará la dirección de la función original antes de aplicar el hook.
 * Ejemplo:
 *   {
 *     0xE65430,                                     <-- Identifica la funcion original
 *     reinterpret_cast<void*>(mouse_detail::down),  <-- Funcion del mod que reemplazará la original
 *     &mouse_detail::originalDown                   <-- Puntero que almacenará la direccion de la funcion original
 *   }
 * La idea es que cuando Nioh ejecute la funcion para procesar la entrada del mouse, en lugar de ejecutar la funcion original, se ejecutará la funcion del mod.
 * la funcion del mod puede decidir si quiere llamar a la funcion original o no, dependiendo de su logica interna.
 */
struct Hook {
    std::uintptr_t rva;
    void* detour;
    void** original;
};

void recordRecoveryError(MH_STATUS status, MH_STATUS& firstError) {
    if (firstError == MH_OK && status != MH_OK) firstError = status;
}

MH_STATUS rollback(const unsigned char* base, const Hook* hooks, std::size_t count,
                   bool activationAttempted) {
    MH_STATUS firstError = MH_OK;
    while (count) {
        const auto& hook = hooks[--count];
        auto* target = const_cast<unsigned char*>(base + hook.rva);
        if (activationAttempted) {
            // A detour may still be using its trampoline after the target is disabled.
            recordRecoveryError(MH_QueueDisableHook(target), firstError);
            const auto status = MH_DisableHook(target);
            if (status != MH_ERROR_DISABLED) recordRecoveryError(status, firstError);
        } else {
            const auto status = MH_RemoveHook(target);
            recordRecoveryError(status, firstError);
            if (status != MH_OK) recordRecoveryError(MH_QueueDisableHook(target), firstError);
        }
    }
    return firstError;
}

} // End anonymous namespace

// ========================================
// Installation
// ========================================

/*
 * Función para instalar los hooks del mouse.
 * Esta función se encarga de instalar los hooks necesarios para interceptar las llamadas al sistema de entrada del mouse.
 */
HookInstallResult installMouse(const unsigned char* base) {

    if (!base) return {"validation"};

    // Verifica todas las firmas de bytes
    for (const auto& signature : signatures)
        if (!matches(base, signature)) return {"signature validation"};

    if (installationClaimed.test_and_set()) return {"installation already attempted"};

    // Prepara los nombres de los botones laterales del mouse
    if (!copyLabel(MouseLabelX1, mouse::XButton1) || !copyLabel(MouseLabelX2, mouse::XButton2))
        return {"label resolution"};

    // Calcula las direcciones absolutas de las funciones originales y las funciones de hook.
    const auto address = [base](std::uintptr_t rva) -> void* {
        return const_cast<unsigned char*>(base + rva);
    };
    MouseCaptureNext = address(0xBCE978);
    MouseCaptureDone = address(0xBCE99F);
    MousePriorityInitDone = address(0xE6876A);
    MousePriorityMarkValid = address(0xE6880D);
    MousePriorityMarkSkip = address(0xE688CD);
    MousePriorityCheckValid = address(0xE68943);
    MousePriorityCheckSkip = address(0xE68A3E);
    MouseLabelHelperDone = address(0xBCA94B);
    MouseLabelHelperInvalid = address(0xBCA925);
    MouseLabelCaptureDone = address(0xBCEA53);
    MouseLabelRowDone = address(0xBCF642);

    // Define que hace cada hook y donde se encuentra la función original
    // Nota: los que terminan en Gate están implementados en MouseNative.asm
    const Hook hooks[] = {
        {0xE650D0, reinterpret_cast<void*>(mouse_detail::activity), &mouse_detail::originalActivity},
        {0xE65430, reinterpret_cast<void*>(mouse_detail::down), &mouse_detail::originalDown},
        {0xE65570, reinterpret_cast<void*>(mouse_detail::released), &mouse_detail::originalReleased},
        {0xE65700, reinterpret_cast<void*>(mouse_detail::pressed), &mouse_detail::originalPressed},
        {0xE68670, reinterpret_cast<void*>(MousePriorityDispatch), &MousePriorityOriginal},
        {0xBCE998, reinterpret_cast<void*>(MouseCaptureGate), &MouseCaptureOriginal},
        {0xE68761, reinterpret_cast<void*>(MousePriorityInitGate), &MousePriorityInitOriginal},
        {0xE68803, reinterpret_cast<void*>(MousePriorityMarkGate), &MousePriorityMarkOriginal},
        {0xE6893A, reinterpret_cast<void*>(MousePriorityCheckGate), &MousePriorityCheckOriginal},
        {0xBCA932, reinterpret_cast<void*>(MouseLabelHelperGate), &MouseLabelHelperOriginal},
        {0xBCEA3F, reinterpret_cast<void*>(MouseLabelCaptureGate), &MouseLabelCaptureOriginal},
        {0xBCF62E, reinterpret_cast<void*>(MouseLabelRowGate), &MouseLabelRowOriginal}
    };

    std::size_t created = 0;
    for (const auto& hook : hooks) {
        const auto status = MH_CreateHook(address(hook.rva), hook.detour, hook.original);
        if (status != MH_OK)
            return {"hook creation", status, rollback(base, hooks, created, false)};
        ++created;
    }
    for (const auto& hook : hooks) {
        const auto status = MH_QueueEnableHook(address(hook.rva));
        if (status != MH_OK)
            return {"hook queueing", status, rollback(base, hooks, created, false)};
    }
    const auto status = MH_ApplyQueued();
    if (status != MH_OK)
        return {"hook activation", status, rollback(base, hooks, created, true)};
    InterlockedExchange(&MouseNativeReady, 1);
    return {};
}
} // End namespace native
