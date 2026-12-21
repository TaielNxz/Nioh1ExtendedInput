# TextView y string_view

Una vista de texto referencia caracteres existentes sin poseerlos ni copiarlos necesariamente.

En el SDK se representa con `N1EI_TextView`, que contiene un puntero constante a caracteres y su longitud en bytes.

```c
typedef struct N1EI_TextView {
    const char* data;
    size_t length;
} N1EI_TextView;
```

| Representación | Significado |
|---|---|
| Puntero nulo, longitud cero | Texto ausente. |
| Puntero no nulo, longitud cero | Texto presente pero vacío. |
| Puntero no nulo, longitud positiva | Vista de texto. |
| Puntero nulo, longitud positiva | Vista inválida. |

El texto se representa en UTF-8 y no necesita terminar en nulo. La longitud mide bytes, no necesariamente caracteres visuales.

En C++, `std::string_view` cumple una función similar; `std::optional<std::string_view>` permite representar también la ausencia.

Una vista solo es válida mientras exista su almacenamiento original. El SDK copia la identidad recibida, pero otros textos pueden seguir siendo vistas prestadas.
