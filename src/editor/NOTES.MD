1. Responsabilidad del componente

Mientras que KeyboardCatalog administra las definiciones de las teclas, EditorCatalogAdapter establece las reglas bajo las cuales esas teclas pueden utilizarse en el editor.

Supongamos que KeyboardCatalog tiene registrada la tecla DIK_GRAVE.

Eso no significa necesariamente que deba permitirse utilizarla en cualquier circunstancia.

EditorCatalogAdapter se encarga de determinar:
- Si la versión del juego es compatible.
- Si una tecla puede capturarse en el editor.
- Si puede utilizarse como tecla principal o modificadora.
- Qué nombre debe mostrarse para esa tecla.
- Cuándo debe conservarse el comportamiento original.

```
┌──────────────────────────────┐
│        KeyboardCatalog       │
│                              │
│ ¿Existe esta tecla?          │
│ ¿Cuáles son sus atributos?   │
└──────────────▲───────────────┘
               │ Consulta
┌──────────────┴───────────────┐
│     EditorCatalogAdapter     │
│                              │
│ ¿Puede utilizarse?           │
│ ¿En qué contexto?            │
│ ¿Cómo debe presentarse?      │
└──────────────────────────────┘
```

Esta separación distingue los datos de las reglas de negocio.

2. Estructura de archivos
```
src/
├── catalog/
│   ├── KeyboardCatalog.h
│   └── KeyboardCatalog.cpp
└── editor/
    ├── EditorCatalogAdapter.h
    └── EditorCatalogAdapter.cpp

tests/
└── EditorCatalogAdapterTest.cpp
```

`EditorCatalogAdapter.h`	Define la interfaz pública y los tipos de datos.
`EditorCatalogAdapter.cpp`	Implementa las reglas del adaptador.
`EditorCatalogAdapterTest.cpp` Comprueba el comportamiento de esas reglas.


3. Relación con los demás componentes
```
EditorBridge
     │
     ▼
EditorCatalogAdapter
     │
     ▼
KeyboardCatalog
```

Componente	Pregunta que responde
KeyboardCatalog	¿Qué definición tiene esta tecla?
EditorCatalogAdapter	¿Qué política corresponde aplicar a esta consulta?
EditorBridge	¿Cómo se comunica esta lógica con los consumidores externos?
Al igual que KeyboardCatalog, el adaptador se compila como una biblioteca estática y no depende directamente de las API de Windows.