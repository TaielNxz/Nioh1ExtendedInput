# Ciclo de vida de una sesión

El ciclo de vida define los estados por los que pasa un recurso y las operaciones que permiten administrarlo.

```text
Creación → Inactiva ⇄ Activa
                │        │
                └───┬────┘
                    ▼
               Destrucción
```

| Operación | Responsabilidad |
|---|---|
| Crear | Validar la interfaz y construir una sesión inactiva. |
| Activar | Solicitar la activación de una extensión compatible. |
| Desactivar | Retirar el proveedor perteneciente a la sesión. |
| Consultar | Conocer el estado de la sesión. |
| Destruir | Liberar el objeto y sus recursos. |

La sesión del SDK posee sus componentes internos. El consumidor conserva el identificador opaco y es responsable de solicitar su destrucción cuando termine de utilizarlo.

Internamente, C++ utiliza destructores para limpiar los recursos asociados. Esta práctica está relacionada con RAII (Resource Acquisition Is Initialization). No se debe volver a utilizar una sesión destruida.
