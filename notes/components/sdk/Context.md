# Contexto y void*

En C, `void*` es un puntero genérico a un objeto. Permite transportar una referencia a un estado sin exponer su tipo concreto en una interfaz.

```c
struct Contador {
    int valor;
};

void incrementar(void* contexto) {
    struct Contador* contador = contexto;
    if (contador != NULL)
        contador->valor++;
}
```

En el ejemplo, el callback recibe el estado de un contador sin que la firma pública dependa de su estructura.

## En el SDK

El contexto permite asociar una consulta con la instancia que la atiende. El propietario de cada contexto debe garantizar su validez durante las operaciones que lo utilizan.

Un puntero genérico no contiene información automática sobre el tipo, el tamaño ni la propiedad de la memoria. Debe convertirse únicamente al tipo que realmente representa y no debe utilizarse después de que el objeto haya sido destruido.
