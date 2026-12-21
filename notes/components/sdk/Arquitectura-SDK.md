# Arquitectura del SDK

El SDK es una capa de interoperabilidad: presenta a otros consumidores una interfaz C para acceder a la lógica independiente desarrollada en C++.

```text
Consumidor del SDK
        │
Interfaz pública C
        │
    N1EI_Session
     ├── SdkHost
     └── EditorBridge
                │
      EditorCatalogAdapter
                │
        KeyboardCatalog
```

| Componente | Responsabilidad |
|---|---|
| KeyboardCatalog | Definiciones de entradas. |
| EditorCatalogAdapter | Políticas y presentación. |
| EditorBridge | Ciclo de vida de la extensión. |
| SdkHost | Adaptación entre contratos C y C++. |
| N1EI_Session | Propiedad del host y el puente. |
| SDK | Fachada pública y códigos de estado. |

`EditorCallbackHost` es un modelo independiente de prueba e implementa el mismo contrato abstracto del host, pero no es una dependencia directa del SDK.

La biblioteca estática no adquiere procesos ni controla directamente el juego. El consumidor conserva la responsabilidad de utilizar el contrato de forma compatible.

Referencias: [SDK](SDK.md), [API y ABI](API-y-ABI.md), [Tipos opacos](Opaque-Types.md).
