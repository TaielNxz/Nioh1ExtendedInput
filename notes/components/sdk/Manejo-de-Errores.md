# Manejo de errores

Una interfaz compatible con C suele utilizar valores de retorno para comunicar el resultado de una operación, en lugar de propagar excepciones de C++.

En el SDK, `N1EI_Status` es un alias de `uint32_t`.

| Estado | Significado |
|---|---|
| N1EI_OK | Operación exitosa. |
| N1EI_INVALID_ARGUMENT | Argumento inválido. |
| N1EI_UNSUPPORTED_ABI | ABI incompatible. |
| N1EI_ACTIVATION_REJECTED | Activación no aceptada. |
| N1EI_ALREADY_ACTIVE | Sesión ya activa. |
| N1EI_NOT_ACTIVE | Sesión no activa. |
| N1EI_OUT_OF_MEMORY | Fallo de reserva de memoria. |

Durante la creación, la implementación convierte `std::bad_alloc` y `std::length_error` en códigos de estado apropiados.

Las excepciones de C++ no deben cruzar el contrato C. Los callbacks deben retornar normalmente. El consumidor debe comprobar el resultado de cada operación antes de continuar y evitar utilizar recursos que no se hayan creado correctamente.
