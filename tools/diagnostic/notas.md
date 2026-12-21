La carpeta src/diagnostic/ contiene una herramienta de diagnóstico independiente, desarrollada para comprobar qué entradas del teclado recibe DirectInput.

1. Contenido
src/
└── diagnostic/
    └── Main.cpp

Este archivo se compila para generar:
build/Nioh1InputProbe.exe

No forma parte de la biblioteca nativa del mod, sino que es una herramienta auxiliar de investigación y diagnóstico.

2. ¿Qué hace?
- Inicializa DirectInput.
- Crea una ventana de diagnóstico.
- Recibe eventos del teclado mientras la ventana tiene el foco.
- Identifica los códigos DIK recibidos.
- Distingue pulsaciones y liberaciones.
- Contabiliza los eventos de DIK_GRAVE.
- Registra los resultados en un archivo CSV.
- Detecta pérdidas de adquisición y desbordamientos del búfer.

3. Funciones principales
El archivo contiene una clase denominada Probe.
Función	Responsabilidad
run()	Inicia la aplicación.
start()	Inicializa DirectInput y el archivo CSV.
tick()	Procesa periódicamente los eventos del teclado.
record()	Registra y contabiliza cada evento.
display()	Actualiza la información visible en la ventana.
wWinMain()	Punto de entrada de la aplicación de Windows.

6. ¿Por qué se desarrolló?
Su objetivo original fue comprobar la siguiente hipótesis:
DirectInput puede recibir correctamente DIK_GRAVE, aunque Nioh no permita asignarla desde su editor.

Esto permite distinguir una limitación del dispositivo o de DirectInput de una restricción propia del juego.

No modifica Nioh ni requiere que esté ejecutándose. Es una herramienta de diagnóstico que captura entradas exclusivamente mientras su propia ventana tiene el foco.

La considero una herramienta útil para futuras investigaciones sobre nuevas teclas. He revisado su código fuente, pero no he ejecutado la aplicación.