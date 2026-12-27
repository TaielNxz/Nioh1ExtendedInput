#ifndef NIOH1_EXTENDED_INPUT_SDK_H
#define NIOH1_EXTENDED_INPUT_SDK_H

#include <stddef.h>
#include <stdint.h>

/* 
C++ normaly modifies function names when compiling to incorporate information related to their parameters and other characteristics.
This mechanism is called name mangling.
By using extern "C", we establish a C-compatible linkage for the corresponding declarations.
The #ifdef __cplusplus condition allows the same header file to be used from both C and C++.
*/
#ifdef __cplusplus
extern "C" {
#endif

// The SDK define explicitly the version of its binary interface.
#define N1EI_SDK_ABI_VERSION 1u


// Status codes used by the SDK to indicate the result of operations. 
// Each code represents a specific outcome or error condition.
typedef uint32_t N1EI_Status;
enum {
    N1EI_OK = 0,
    N1EI_INVALID_ARGUMENT = 1,
    N1EI_UNSUPPORTED_ABI = 2,
    N1EI_ACTIVATION_REJECTED = 3,
    N1EI_ALREADY_ACTIVE = 4,
    N1EI_NOT_ACTIVE = 5,
    N1EI_OUT_OF_MEMORY = 6
};

// Roles for keys in the editor
enum {
    N1EI_ROLE_PRIMARY = 0,
    N1EI_ROLE_ADDITIONAL = 1,
    N1EI_ROLE_OTHER = 2
};

// Languages supported by the editor for displaying key labels
enum {
    N1EI_LANGUAGE_SPANISH = 0,
    N1EI_LANGUAGE_ENGLISH = 1,
    N1EI_LANGUAGE_OTHER = 2
};


/* Borrowed UTF-8 bytes. A null pointer with length zero represents an absent label. */
typedef struct N1EI_TextView {
    const char* data;
    size_t length;
} N1EI_TextView;



/* Callbacks for query operations. */
typedef struct N1EI_QueryCallbacksV1 {
    uint32_t abi_version;
    size_t struct_size;
    void* context;
    int (*can_capture)(void* context, uint32_t code, uint32_t role, int original_allowed);
    N1EI_TextView (*display_name)(void* context, uint32_t code, uint32_t role, uint32_t language, N1EI_TextView original_label);
} N1EI_QueryCallbacksV1;

/* A session and its queries are single-threaded. Callbacks must return normally
 * and must not reenter the session lifecycle. A rejected registration must not
 * retain the borrowed table. Unregistration must detach that provider and
 * discard the table and its context before returning, with no queries in flight.
 */
typedef int (*N1EI_RegisterQueries)(void* context, const N1EI_QueryCallbacksV1* queries);
typedef void (*N1EI_UnregisterQueries)(void* context, const N1EI_QueryCallbacksV1* queries);

typedef struct N1EI_HostV1 {
    uint32_t abi_version;
    size_t struct_size;
    void* context;
    N1EI_TextView product_version;
    N1EI_TextView sha256;
    N1EI_RegisterQueries register_queries;
    N1EI_UnregisterQueries unregister_queries;
} N1EI_HostV1;


/**
 * Estructura que representa una sesión del SDK.
 */
typedef struct N1EI_Session N1EI_Session;


// ======================================================================================================================= //
// Funciones públicas del SDK (declaración)
// ======================================================================================================================= //

/**
 * Obtiene la versión del ABI del SDK.
 * @return La versión del ABI.
 */
uint32_t n1ei_sdk_abi_version(void);

/**
 * Crea una nueva sesión del SDK.
 * @param host Puntero a la estructura que define el host.
 * @param session Puntero a un puntero de sesión donde se almacenará la nueva sesión creada.
 * @return Código de estado que indica el resultado de la operación.
 */
N1EI_Status n1ei_sdk_create(const N1EI_HostV1* host, N1EI_Session** session);

/**
 * Activa la sesión del SDK.
 * @param session Puntero a la sesión que se desea activar.
 * @return Código de estado que indica el resultado de la operación.
 */
N1EI_Status n1ei_sdk_activate(N1EI_Session* session);

/**
 * Desactiva la sesión del SDK.
 * @param session Puntero a la sesión que se desea desactivar.
 * @return Código de estado que indica el resultado de la operación.
 */
N1EI_Status n1ei_sdk_deactivate(N1EI_Session* session);

/**
 * Verifica si la sesión del SDK está activa.
 * @param session Puntero a la sesión que se desea verificar.
 * @return 1 si la sesión está activa, 0 si no lo está.
 */
int n1ei_sdk_is_active(const N1EI_Session* session);

/**
 * Destruye la sesión del SDK y libera los recursos asociados.
 * @param session Puntero a la sesión que se desea destruir.
 */
void n1ei_sdk_destroy(N1EI_Session* session);

#ifdef __cplusplus
}
#endif

#endif
