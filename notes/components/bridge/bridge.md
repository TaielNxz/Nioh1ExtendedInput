1. Responsabilidad del componente

El componente EditorBridge es el encargado de conectar las reglas definidas por EditorCatalogAdapter con el entorno que necesita utilizarlas. 
Además, administra el ciclo de vida de la extensión.

Hasta ahora, hemos analizado componentes que únicamente almacenan información y toman decisiones. Con EditorBridge comenzamos a conectar esos componentes entre sí.

Podemos diferenciar los tres componentes estudiados de la siguiente manera:

Componente	Responsabilidad
KeyboardCatalog	Define las teclas disponibles.
EditorCatalogAdapter	Establece las reglas para utilizar esas teclas.
EditorBridge	Administra y conecta esas reglas con un consumidor.
El puente no define nuevas teclas ni determina sus restricciones. Delega esas responsabilidades a los componentes anteriores.
```
           EditorBridgeHost
                   │
                   │ Consultas
                   ▼
              EditorBridge
                   │
                   ▼
          EditorCatalogAdapter
                   │
                   ▼
            KeyboardCatalog
```

2. Estructura de archivos
```
src/
└── bridge/
    ├── EditorBridge.h
    ├── EditorBridge.cpp
    └── EditorBridgeHost.h

tests/
└── EditorBridgeTest.cpp
```

Archivo	Responsabilidad
EditorBridge.h	Define la clase principal.
EditorBridge.cpp	Implementa la activación, desactivación y delegación de consultas.
EditorBridgeHost.h	Define las interfaces de comunicación.
EditorBridgeTest.cpp	Comprueba la integración y el ciclo de vida del puente.



#### Función activate()
Es una de las funciones más importantes del componente.

Su responsabilidad consiste en preparar los componentes internos y establecer su conexión con el host.

Conceptualmente, sigue este proceso:
```
                  activate()
                      │
                      ▼
             ¿Ya está activo?
              │             │
             Sí             No
              │             │
           Rechazar         ▼
                    Preparar adaptador
                            │
                            ▼
                  Comprobar compatibilidad
                            │
                            ▼
                   Preparar el catálogo
                            │
                            ▼
                   Registrar consultas
                            │
                            ▼
                     Estado activo
```

#### Función deactivate()
Esta operación administra el proceso inverso.
                deactivate()
                     │
                     ▼
             ¿Está activo?
              │           │
             No           Sí
              │           │
           Rechazar       ▼
                 Retirar las consultas
                          │
                          ▼
                   Destruir adaptador
                          │
                          ▼
                   Restaurar catálogo
                          │
                          ▼
                    Estado inactivo

El orden es importante porque el adaptador y el catálogo no deben destruirse mientras el host todavía pueda utilizarlos.

El contrato de EditorBridgeHost establece que la retirada de un proveedor debe finalizar cuando el host ya no pueda realizar nuevas consultas a ese proveedor.


#### Destructor
EditorBridge::~EditorBridge() {
    deactivate();
}

Cuando el objeto se destruye, intenta desactivarse automáticamente.

Esto se relaciona con un principio muy importante de C++ denominado RAII (Resource Acquisition Is Initialization), según el cual la vida útil de un objeto administra también la liberación de los recursos asociados.

En sentido estricto, aquí la adquisición de la vinculación sucede mediante activate() y no en el constructor, pero la limpieza queda igualmente asociada al destructor.

De esta manera, si el puente sale de su ámbito de vida, procura retirar sus consultas automáticamente.


11. Delegación de consultas
EditorBridge implementa las dos operaciones heredadas de EditorQueryCallbacks:
- canCapture()
- displayName()
Sin embargo, no contiene las reglas necesarias para responderlas.

Utiliza delegación, es decir, transmite la responsabilidad a EditorCatalogAdapter.
         Consulta recibida
                 │
                 ▼
           EditorBridge
                 │
        ¿Existe adaptador?
          │           │
         Sí           No
          │           │
          ▼           ▼
      Delegar al    Conservar el
       adaptador    resultado previo

De esta manera, las reglas de asignación siguen estando centralizadas en el adaptador.

Un detalle técnico es que las funciones de consulta comprueban si adapter_ contiene un objeto, en lugar de consultar directamente active_. El registro y la retirada coordinados con el host son los que permiten mantener consistente ese ciclo de vida.