1. Responsabilidad del componente

KeyboardCatalog es el componente que se encarga de de administrar el catálogo de teclas que el mod contempla.

Sus responsabilidades son:
- Almacenar las 80 definiciones de teclas originales.
- Almacenar las definiciones de teclas adicionales (por el momento solo una: DIK_GRAVE).
- Registrar las teclas adicionales.
- Buscar una tecla mediante su código DIK.
- Proporcionar su identificador y sus nombres en español e inglés.
- Informar cuántas teclas contiene el catálogo.


2. Estructura de archivos
El componente está formado por los siguientes archivos:

Nioh1ExtendedInput_v1/
├── src/
│   └── catalog/
│       ├── KeyboardCatalog.h
│       └── KeyboardCatalog.cpp
└── tests/
    └── KeyboardCatalogTest.cpp

KeyboardCatalog.h	Define la interfaz pública y los tipos de datos.
KeyboardCatalog.cpp	Contiene la implementación del catálogo.

KeyboardCatalogTest.cpp	
Comprueba que el componente funciona correctamente.
Los tests utilizan como referencia el archivo: research/knowledge-base/paso-3/entrada/teclado/codigos.csv

3. Relación con los demás componentes
KeyboardCatalog se compila como una biblioteca estática de C++17, según el CMakeLists.txt.
El componente que depende directamente de ella es EditorCatalogAdapter.
┌───────────────────────────────┐
│      EditorCatalogAdapter     │
│                               │
│ Determina las reglas de uso   │
└───────────────┬───────────────┘
                │ depende de
                ▼
┌───────────────────────────────┐
│        KeyboardCatalog        │
│                               │
│ Proporciona las definiciones  │
│ de teclado.                   │
└───────────────────────────────┘