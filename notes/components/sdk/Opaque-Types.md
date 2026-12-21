# Tipos opacos (Opaque Types)

Un tipo opaco es un tipo cuya representación interna no se expone al consumidor. El encabezado público solo declara su existencia.

```c
typedef struct Documento Documento;
```

El consumidor puede conservar un puntero `Documento*`, pero no acceder a sus atributos ni conocer su tamaño a partir de esa declaración.

## En el SDK

`N1EI_Session` es un tipo opaco. La definición interna está en el archivo .cpp y reúne el host del SDK y el puente.

Ventajas:

- Encapsula el estado y las dependencias internas.
- Evita obligar al consumidor a utilizar clases de C++.
- Permite evolucionar la implementación privada sin cambiar necesariamente la interfaz pública.

La creación y destrucción de la sesión se realizan mediante las funciones públicas de la biblioteca; el consumidor no debe liberar directamente la memoria del objeto opaco.
