# Versionado de ABI

Una interfaz binaria puede evolucionar. Si cambian los tamaños o la disposición de las estructuras, los tipos públicos o las convenciones de las funciones, los consumidores compilados anteriormente podrían dejar de ser compatibles.

## abi_version

Identifica la versión del contrato binario. El SDK actual establece la versión 1 mediante `N1EI_SDK_ABI_VERSION`.

## struct_size

Indica el tamaño de la estructura que proporciona el consumidor. Permite detectar estructuras incompletas antes de leer sus campos.

## Diferencia con la versión del producto

La versión de ABI describe el contrato del SDK; la versión del producto y su SHA-256 describen la identidad de la compilación con la que se pretende trabajar. Son comprobaciones diferentes.

El versionado y el tamaño ayudan a detectar incompatibilidades, pero no garantizan una compatibilidad automática entre distintas arquitecturas, compiladores o futuras versiones.
