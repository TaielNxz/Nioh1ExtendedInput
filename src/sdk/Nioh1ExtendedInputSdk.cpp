#include "Nioh1ExtendedInputSdk.h"
#include "EditorBridge.h"

#include <new>
#include <stdexcept>
#include <string>

namespace {
bool validView(N1EI_TextView view) noexcept {
    return view.data != nullptr || view.length == 0;
}

std::string copyText(N1EI_TextView view) {
    return view.data ? std::string(view.data, view.length) : std::string{};
}

EditorKeyRole keyRole(uint32_t role) noexcept {
    if (role == N1EI_ROLE_PRIMARY) return EditorKeyRole::Primary;
    if (role == N1EI_ROLE_ADDITIONAL) return EditorKeyRole::Additional;
    return EditorKeyRole::Other;
}

EditorLanguage labelLanguage(uint32_t language) noexcept {
    if (language == N1EI_LANGUAGE_SPANISH) return EditorLanguage::Spanish;
    if (language == N1EI_LANGUAGE_ENGLISH) return EditorLanguage::English;
    return EditorLanguage::Other;
}


/*
Esta clase cumple un papel similar a EditorCallbackHost pero con una responsabilidad adicional: 
traducir entre los contratos de C y las interfaces internas de C++.
Entre sus funciones se encuentran:
- Conservar una copia de la identidad recibida.
- Implementar EditorBridgeHost.
- Administrar el proveedor de consultas.
- Traducir los roles y los idiomas.
- Convertir las representaciones de texto.
- Comunicar las operaciones del consumidor a los componentes internos.
*/
class SdkHost final : public EditorBridgeHost {
public:

    /* Constructor that initializes the SdkHost with the provided host definition.
     * It copies the product version and SHA256 from the host definition, sets up the context, and initializes the callbacks.
     */
    explicit SdkHost(const N1EI_HostV1& host)
        : productVersion_(copyText(host.product_version)), sha256_(copyText(host.sha256)),
          context_(host.context), register_(host.register_queries), unregister_(host.unregister_queries),
          callbacks_{N1EI_SDK_ABI_VERSION, sizeof(N1EI_QueryCallbacksV1), this, capture, name} {}

    /** 
     * Devuelve la identidad de la construcción del juego que contiene la versión del producto y el SHA256.
     */
    GameBuildIdentity buildIdentity() const noexcept override {
        return {productVersion_, sha256_};
    }

    /**
     * Registra las consultas del editor.
     */
    bool registerQueries(const EditorQueryCallbacks& queries) noexcept override {
        if (registered_) return false;
        registered_ = &queries;
        if (register_(context_, &callbacks_)) return true;
        registered_ = nullptr;
        return false;
    }

    /**
     * Elimina las consultas del editor.
     */
    void unregisterQueries(const EditorQueryCallbacks& queries) noexcept override {
        if (registered_ != &queries) return;
        unregister_(context_, &callbacks_);
        registered_ = nullptr;
    }

private:

    /** Función de callback para capturar eventos.
     * @param context Contexto proporcionado por el host.
     * @param code Código del evento.
     * @param role Rol del evento.
     * @param originalAllowed Indica si el evento original está permitido.
     * @return 1 si se puede capturar el evento, 0 en caso contrario.
     */
    static int capture(void* context, uint32_t code, uint32_t role, int originalAllowed) {
        const auto* host = static_cast<const SdkHost*>(context);
        if (!host || !host->registered_) return originalAllowed != 0;
        return host->registered_->canCapture(code, keyRole(role), originalAllowed != 0);
    }

    /** Función de callback para obtener el nombre a mostrar.
     * @param context Contexto proporcionado por el host.
     * @param code Código del evento.
     * @param role Rol del evento.
     * @param language Idioma en el que se desea el nombre.
     * @param originalLabel Etiqueta original del evento.
     * @return Estructura N1EI_TextView que contiene el nombre a mostrar.
     */
    static N1EI_TextView name(void* context, uint32_t code, uint32_t role, uint32_t language, N1EI_TextView originalLabel) {
        const auto* host = static_cast<const SdkHost*>(context);
        if (!host || !host->registered_ || !validView(originalLabel)) return originalLabel;
        EditorQueryCallbacks::Label original;
        if (originalLabel.data) original = std::string_view(originalLabel.data, originalLabel.length);
        const auto label = host->registered_->displayName(code, keyRole(role), labelLanguage(language), original);
        return label ? N1EI_TextView{label->data(), label->size()} : N1EI_TextView{nullptr, 0};
    }

    std::string productVersion_;
    std::string sha256_;
    void* context_;
    N1EI_RegisterQueries register_;
    N1EI_UnregisterQueries unregister_;
    N1EI_QueryCallbacksV1 callbacks_;
    const EditorQueryCallbacks* registered_ = nullptr;
};
}

// Estructura que representa una sesión del SDK.
struct N1EI_Session {
    explicit N1EI_Session(const N1EI_HostV1& definition) : host(definition), bridge(host) {}
    SdkHost host;
    EditorBridge bridge;
};


// ======================================================================================================================= //
// Funciones públicas del SDK (implementación)
// ======================================================================================================================= //

/**
 * Obtiene la versión del ABI del SDK.
 * @return La versión del ABI.
 */
uint32_t n1ei_sdk_abi_version(void) {
    return N1EI_SDK_ABI_VERSION;
}

/**
 * Crea una nueva sesión del SDK.
 * @param host Puntero a la definición del host.
 * @param session Puntero a donde se almacenará el puntero a la nueva sesión.
 * @return Código de estado que indica el resultado de la operación.
 */
N1EI_Status n1ei_sdk_create(const N1EI_HostV1* host, N1EI_Session** session) {
    if (!session) return N1EI_INVALID_ARGUMENT;
    *session = nullptr;
    if (!host || host->struct_size < sizeof(N1EI_HostV1)) return N1EI_INVALID_ARGUMENT;
    if (host->abi_version != N1EI_SDK_ABI_VERSION) return N1EI_UNSUPPORTED_ABI;
    if (!host->register_queries || !host->unregister_queries ||
        !validView(host->product_version) || !validView(host->sha256)) return N1EI_INVALID_ARGUMENT;

    try {
        *session = new N1EI_Session(*host);
        return N1EI_OK;
    } catch (const std::bad_alloc&) {
        return N1EI_OUT_OF_MEMORY;
    } catch (const std::length_error&) {
        return N1EI_INVALID_ARGUMENT;
    }
}

/**
 * Activa la sesión.
 * @param session Puntero a la sesión que se desea activar.
 * @return Código de estado que indica el resultado de la operación.
 */
N1EI_Status n1ei_sdk_activate(N1EI_Session* session) {
    if (!session) return N1EI_INVALID_ARGUMENT;
    if (session->bridge.isActive()) return N1EI_ALREADY_ACTIVE;
    return session->bridge.activate() ? N1EI_OK : N1EI_ACTIVATION_REJECTED;
}

/**
 * Desactiva la sesión.
 * @param session Puntero a la sesión que se desea desactivar.
 * @return Código de estado que indica el resultado de la operación.
 */
N1EI_Status n1ei_sdk_deactivate(N1EI_Session* session) {
    if (!session) return N1EI_INVALID_ARGUMENT;
    return session->bridge.deactivate() ? N1EI_OK : N1EI_NOT_ACTIVE;
}

/**
 * Verifica si la sesión está activa.
 * @param session Puntero a la sesión que se desea verificar.
 * @return 1 si la sesión está activa, 0 si no lo está.
 */
int n1ei_sdk_is_active(const N1EI_Session* session) {
    return session && session->bridge.isActive();
}

/**
 * Destruye la sesión del SDK y libera los recursos asociados.
 * @param session Puntero a la sesión que se desea destruir.
 */
void n1ei_sdk_destroy(N1EI_Session* session) {
    delete session;
}