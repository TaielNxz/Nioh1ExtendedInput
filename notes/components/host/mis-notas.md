1. Responsabilidad del componente

La relación entre ellos puede representarse de esta manera:
```
EditorCallbackHost
        │
        ▼
   EditorBridge
        │
        ▼
EditorCatalogAdapter
        │
        ▼
 KeyboardCatalog
```
Sin embargo, EditorCallbackHost también dispone de su propio catálogo original. Esto le permite funcionar independientemente de que la extensión esté activada.



2. Calbacks en C++

Un callback es una operación que un componente proporciona a otro para que este último pueda invocarla cuando sea necesario.

Por ejemplo, imaginemos un editor de asignaciones que necesita decidir si una tecla está permitida.

En lugar de tener todas las reglas implementadas directamente, puede consultar a otro componente:
```
Editor
   │
   │ ¿Puedo utilizar esta tecla?
   ▼
Callback de validación
   │
   ▼
Respuesta
```
Los callbacks permiten separar al componente que necesita una operación del componente que conoce su implementación.

En este proyecto, los callbacks se representan mediante una *interfaz de C++ con métodos virtuales*:
Ejemplo:

```
class EditorQueryCallbacks {
public:
    virtual ~EditorQueryCallbacks() = default;

    virtual bool canCapture(
        std::uint32_t code,
        EditorKeyRole role,
        bool originalAllowed
    ) const noexcept = 0;

    virtual Label displayName(
        std::uint32_t code,
        EditorKeyRole role,
        EditorLanguage language,
        Label originalLabel
    ) const noexcept = 0;
};
```
No se utilizan punteros a funciones individuales, sino un objeto que implementa ambas operaciones mediante polimorfismo.