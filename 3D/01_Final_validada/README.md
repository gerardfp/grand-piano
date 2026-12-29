# Versión final · Tapa V15 con pivotes finos

La [tapa validada](01_Tapa.3mf) tiene pivotes de 3,24 mm y coincide con el original de referencia `Piano_Montaje/Imprimir/01_Tapa.3mf`.

Esta carpeta contiene el juego completo de 23 piezas. La placa 05 corresponde a la bandeja cerrada V10 con los cuatro alojamientos MX integrados. La referencia exacta de la bandeja impresa está por confirmar.

| Placa | Piezas por piano |
|---|---|
| 01 | Una tapa con doce pivotes de 3,24 mm |
| 02 | Tres rejillas, nueve puentes y dos listones para la OLED |
| 03 | Tres difusores de PLA blanco de 0,8 mm |
| 04 | Cuatro teclas |
| 05 | Una bandeja cerrada |

Abre los cinco archivos por separado en Bambu Studio, a escala 100 %. Conserva las orientaciones y selecciona el perfil de PLA de tu impresora. Para los difusores usa cuatro capas macizas de 0,20 mm.

## Componentes y montaje

Para un piano necesitas una RP2040-Zero, una minibreadboard de 170 puntos, cuatro interruptores MX de tres pines, una OLED I²C de 128 × 32, un zumbador KY-006 y tres tramos de cuatro LED WS2812B de 60 LED/m. Prepara los cables de conexión y un cable USB-C. Consulta el [esquema de conexiones](../../README.md#montaje-y-carga).

1. Con la alimentación desconectada, instala los interruptores y conecta los cables antes de colocar la breadboard. Alinea la RP2040 con la abertura USB-C.
2. Apoya la tapa boca abajo. Coloca cada difusor y luego su rejilla con los seis pivotes hacia arriba. Centra los LED mirando al difusor y sitúa los conectores en los rebajes laterales.
3. Sujeta cada tira con tres puentes, uno entre cada par de LED y con el resalte hacia la tira. Respeta el recorrido en zigzag visto desde el lado de las teclas.
4. Mirando el interior con el visor arriba, coloca los pines de la OLED hacia la derecha. Asegura los listones sobre los márgenes de la placa sin presionar el cristal.
5. Comprueba el recorrido de las teclas y que los cables queden libres. Prueba la pantalla, las doce luces y el sonido antes del cierre.
