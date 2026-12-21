# SDK — Software Development Kit

Un SDK (kit de desarrollo de software) reúne bibliotecas, interfaces, documentación y ejemplos que permiten utilizar las funcionalidades de otro sistema sin conocer toda su implementación.

## En Nioh1ExtendedInput

El SDK ofrece una interfaz compatible con C para utilizar la lógica interna desarrollada en C++: el catálogo, las reglas del editor y el ciclo de vida de la extensión.

| Elemento | Función |
|---|---|
| `Nioh1ExtendedInputSdk.h` | Interfaz pública. |
| `Nioh1ExtendedInputSdk.cpp` | Implementación de la interfaz. |
| `Nioh1ExtendedInputSdk.lib` | Biblioteca estática compilada. |
| `Nioh1ExtendedInputSdkTest.c` | Cliente de prueba escrito en C. |
| `docs/sdk.md` | Contrato de utilización. |

El SDK no captura entradas físicas ni controla directamente el editor del juego. Depende de un consumidor que implemente los servicios definidos en su contrato.

Véase [API y ABI](API-y-ABI.md) y [Arquitectura del SDK](Arquitectura-SDK.md).
