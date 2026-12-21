# API y ABI

## API — Application Programming Interface

Es el contrato a nivel de código fuente: nombres de funciones, parámetros, tipos de retorno y comportamiento esperado.

Por ejemplo, `int sumar(int a, int b);` declara una operación que un programador puede utilizar.

## ABI — Application Binary Interface

Es el contrato a nivel binario que permite comunicar componentes compilados. Incluye convenciones de llamada, representación de símbolos, tamaños de tipos, alineación de estructuras y transmisión de argumentos y resultados.

| API | ABI |
|---|---|
| Código fuente | Código compilado |
| Qué operaciones ofrece una biblioteca | Cómo se comunican esas operaciones |
| Puede mantenerse aunque cambie la implementación | Requiere preservar las convenciones binarias compatibles |

Dos bibliotecas pueden tener la misma API pero ABI incompatibles. El SDK utiliza una ABI de C versionada, aunque la implementación sea C++.

Véase [Interoperabilidad C y C++](Interoperabilidad-C-CPP.md) y [Versionado de ABI](Versionado-ABI.md).
