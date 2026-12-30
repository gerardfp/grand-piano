# Grand Piano

<p align="center">
  <img src="GrandPiano-portada.png" width="480" alt="Grand Piano azul con cuatro teclas blancas y doce luces de colores">
</p>

Juego de cuatro teclas para RP2040-Zero. Pulsa la tecla situada bajo la luz más brillante de la fila inferior. Cada acierto suma un punto, hace bajar las luces y avanza la melodía. Si fallas, los doce LED se ponen rojos durante medio segundo. Puedes reintentar la misma nota. El reloj arranca con el primer acierto, que ya suma un punto. A partir de entonces sigue corriendo incluso si fallas.

## Cómo jugar

En el menú, de izquierda a derecha, las teclas aumentan el tiempo, lo reducen, cambian de canción e inician la partida. Puedes elegir entre 10 y 120 segundos en pasos de 10. El valor inicial es de 30 segundos.

Durante la partida la pantalla muestra solo los segundos restantes y los puntos. En el menú principal los cambios de tiempo se aplican al soltar la tecla. Pulsa **1 y 2 juntas** para configurar el piano.

- **1 · Ranking** — Verás el Top 5 de la duración seleccionada. Recorre los puestos con 1 y 2. La tecla 3 avanza al primer puesto de la siguiente duración sin cambiar el tiempo de juego. Después de 120 s vuelve a 10 s. Vuelve con 4.
- **2 · Volumen** — Baja con 1 y sube con 2. Cada cambio reproduce un tono de prueba salvo en silencio (0). El máximo es 5. Pulsa 4 para guardar en la Flash y volver.
- **4 · Volver** — Regresa al menú principal.

Las cinco mejores puntuaciones se guardan en la Flash y se conservan al apagar el piano. Cada duración tiene su propio Top 5 compartido entre todas las canciones. Hace falta al menos un punto. En caso de empate tiene prioridad quien llegó antes.

Si entras en el top 5, los doce LED muestran un arcoíris en movimiento. Las teclas 1, 2 y 3 avanzan la letra correspondiente de A a Z y vuelven a A. Para guardar, pulsa y suelta cuatro veces seguidas la tecla 4. Cambiar una letra reinicia el contador. Espera a que aparezca el resultado antes de apagar.

La pantalla final alterna los puntos y la duración de la partida con los puestos de la clasificación cada dos segundos. Pulsa 1 → 2 → 3 → 4 para volver al menú.

## Montaje y carga

| Componente | Conexión en la RP2040-Zero |
| --- | --- |
| Teclas 1 a 4, de izquierda a derecha | GP3, GP2, GP1 y GP0. El otro terminal de cada una va a GND |
| Zumbador pasivo KY-006 | Señal a GP4 y negativo a GND |
| 12 LED WS2812B | DIN a GP5, alimentación de 5 V y GND común |
| OLED SSD1306 de 128 × 32 | SDA a GP14, SCL a GP15, alimentación de 3,3 V y GND. Dirección 0x3C |

Con la alimentación desconectada, monta las tres filas en zigzag. Vistas desde las teclas, la cadena empieza abajo a la izquierda, recorre la fila central en sentido inverso y termina arriba a la derecha. Comprueba que la breadboard no una GPIO distintos de la fila transversal de pines.

En Arduino IDE instala el paquete de placas de Earle Philhower y selecciona **Waveshare RP2040 Zero**. Instala **Adafruit NeoPixel** y **U8g2**. Abre [GrandPiano.ino](GrandPiano/GrandPiano.ino) y pulsa **Subir**. Mantén los dos archivos de cabecera junto al programa.

## Pruebas

Desde la raíz del repositorio, con un compilador C++17, ejecuta

```sh
g++ -std=c++17 -Wall -Wextra pruebas/grand_piano.cpp -o /tmp/grand-piano-test
/tmp/grand-piano-test
```

Las pruebas comprueban la lógica del juego. Para verificar el montaje, inicia una partida y comprueba que la tecla que indica la OLED coincide con la luz inferior.

## Diseños 3D para Bambu Studio

La **tapa validada es la V15 con pivotes de 3,24 mm**. El archivo `01_Tapa.3mf` de ambos conjuntos es idéntico al original de referencia `Piano_Montaje/Imprimir/01_Tapa.3mf`.

| Montaje | Tapa | Bandeja |
|---|---|---|
| [Versión final](3D/01_Final_validada) | [V15 de pivotes finos](3D/01_Final_validada/01_Tapa.3mf) | Cerrada V10 |
| [Prototipo completo](3D/02_Prototipo_validado) | [V15 de pivotes finos](3D/02_Prototipo_validado/01_Tapa.3mf) | Abierta V10 |

Elige una carpeta e imprime sus cinco placas para obtener las 23 piezas de un piano. Las bandejas incluidas son las V10. Falta confirmar si corresponden a las que se imprimieron en las pruebas físicas.

### Mejoras pendientes de validación

La [tapa de pivotes de 6 mm](3D/03_Mejoras/01_Pivotes_6mm) requiere sus propias rejillas y difusores. Para comprobar el ajuste antes de imprimir la tapa completa, empieza por la [muestra de una fila](3D/03_Mejoras/01_Pivotes_6mm/Muestra).
