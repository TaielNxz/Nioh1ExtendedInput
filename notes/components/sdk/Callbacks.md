# Callbacks

Un callback es una función u operación entregada a otro componente para que la invoque cuando la necesite.

## Ejemplo conceptual en C

```c
typedef void (*Notificar)(int valor);

void mostrarResultado(Notificar notificar) {
    if (notificar != NULL)
        notificar(42);
}
```

La función receptora no necesita conocer la implementación concreta de la notificación. Solo conoce la firma del callback.

## En el SDK

El contrato público agrupa operaciones de consulta y servicios proporcionados por el consumidor. En C se representan mediante punteros a funciones; los componentes internos de C++ utilizan interfaces con métodos virtuales.

Esta separación favorece el bajo acoplamiento y permite utilizar consumidores simulados en pruebas.

El proveedor y su contexto deben permanecer válidos mientras estén registrados. La retirada debe completarse antes de destruirlos. El contrato actual del proyecto es de un solo hilo.

Véase [Contexto](Context.md).
