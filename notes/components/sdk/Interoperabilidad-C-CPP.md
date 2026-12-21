# Interoperabilidad entre C y C++

Una biblioteca implementada en C++ puede presentar una interfaz consumible desde C si expone tipos y funciones compatibles con el contrato binario de C.

## extern "C"

```cpp
#ifdef __cplusplus
extern "C" {
#endif

int sumar(int a, int b);

#ifdef __cplusplus
}
#endif
```

`extern "C"` establece vinculación de lenguaje C cuando el encabezado se compila como C++. El condicional evita que un compilador C interprete esa sintaxis de C++.

## Name mangling

Los compiladores de C++ modifican los símbolos para distinguir, por ejemplo, funciones sobrecargadas con el mismo nombre. La vinculación C facilita que un consumidor encuentre un símbolo según las convenciones de C de su plataforma.

## En el SDK

La interfaz pública utiliza enteros, estructuras, punteros y funciones. Los tipos internos de C++ quedan encapsulados. Se sigue necesitando una plataforma y un entorno de compilación compatibles; `extern "C"` no garantiza compatibilidad universal ni convierte una biblioteca estática en una DLL.
