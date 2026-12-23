#pragma once // Evita que el contenido del archivo se incluya más de una vez dentro de una misma unidad de compilación.

namespace native {
bool installMouse(const unsigned char* gameBase);
}


/*
 * Notas:
 * La función installMouse se encarga de instalar los hooks del mouse en el juego.
 * @param gameBase La dirección base del juego.
 * @return true si la extencion del mouse se instaló correctamente, false en caso contrario.
 *
 * Para que retorne true, se requiere que se verifiquen...
 *   1. las firmas de los bytes en la dirección base del ejecutable
 *   2. y que se instalen correctamente los hooks.
 * Todo esto se puede verificar en MouseNative.cpp
 *
 *
 * MouseNative.h se implementa en MouseNative.cpp y se llama desde Module.cpp
 * ---------------------------        ------------------------------     -----------------------------
 * |       Module.cpp        |   -->  |       MouseNative.h        | --> |      MouseNative.cpp      |
 * | Solicita la instalación |        | Declara la función pública |     | Implementa la instalación |
 * ---------------------------        ------------------------------     -----------------------------
 * Expone únicamente la función que necesitan los demás componentes y mantiene ocultos los detalles de implementación.
*/
