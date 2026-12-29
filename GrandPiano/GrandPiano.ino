#include <atomic>
#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_NeoPixel.h>
#include "Juego.h"

Juego juego;
Botones botones;
Adafruit_NeoPixel leds(12, 5, NEO_GRB + NEO_KHZ800);
U8G2_SSD1306_128X32_UNIVISION_F_2ND_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
constexpr unsigned pinesTeclas[] = {3, 2, 1, 0}; // De izquierda a derecha
constexpr unsigned buzzer = 4;
constexpr uint32_t colores[] = {0xFF0000,0x00FF00,0x0055FF,0xFFBB00};
uint32_t comienzoNota;
bool sonando = false;
std::atomic<uint32_t> pantalla{0};

// Coordenadas vistas desde el jugador. Fila 2 junto a las teclas.
constexpr bool inicioAbajo = true;
constexpr bool inicioDerecha = false;
unsigned pixelFila(unsigned fila, unsigned tecla) {
  unsigned tramo = inicioAbajo ? 2-fila : fila;
  bool invertida = inicioDerecha != (tramo == 1);
  return 4*tramo + (invertida ? 3-tecla : tecla);
}

void columna(unsigned i, uint32_t color) {
  for (unsigned f=0;f<3;++f) leds.setPixelColor(pixelFila(f,i),color);
}

void publicar(uint32_t ahora) {
  // Instantánea atómica compartida con la OLED.
  uint32_t vista = juego.estado | (juego.segundos(ahora)<<2) |
    (juego.cancion<<9) | (juego.paso<<11) | (juego.filas[2]<<13) |
    (juego.puntos<<15);
  static bool rojoAnterior = false;
  if (vista == pantalla.load() && rojoAnterior == juego.bloqueado) return;
  rojoAnterior = juego.bloqueado;
  pantalla.store(vista);
  leds.clear();
  if (juego.bloqueado) {
    leds.fill(0xFF0000);
  } else if (juego.estado == JUGANDO) {
    for (unsigned f=0; f<3; ++f) {
      unsigned tecla = juego.filas[f];
      uint32_t color = colores[tecla];
      // La fila inferior destaca sobre las dos pistas siguientes.
      if (f==0) color = (color >> 2) & 0x3F3F3F;
      if (f==1) color = (color >> 1) & 0x7F7F7F;
      leds.setPixelColor(pixelFila(f,tecla),color);
    }
  }
  if (juego.estado == FINAL)
    for (unsigned i=0;i<juego.paso;i++) columna(i,colores[i]);
  leds.show();
}

void setup() {
  Serial.begin(115200);
  for (int i=0;i<4;i++) pinMode(pinesTeclas[i],INPUT_PULLUP);
  pinMode(buzzer,OUTPUT);
  analogWriteRange(255);
  analogWrite(buzzer,0);
  leds.begin();
  leds.setBrightness(40);
  randomSeed(rp2040.hwrand32());
  publicar(millis());
}

void loop() {
  uint32_t ahora = millis();
  unsigned lectura = 0;
  for (unsigned i=0;i<4;i++) if (!digitalRead(pinesTeclas[i])) lectura |= 1u<<i;
  juego.actualizar(ahora);
  // Consumir también las pulsaciones iniciadas al final del bloqueo.
  static unsigned ignoradas = 0;
  ignoradas &= lectura;
  if (juego.bloqueado) ignoradas |= lectura;
  unsigned nuevas = botones.flancos(lectura,ahora) & ~ignoradas;
  if (sonando && (juego.estado != JUGANDO || ahora-comienzoNota >= 230)) {
    analogWrite(buzzer,0);
    sonando = false;
  }
  if (nuevas) {
    unsigned hz = juego.pulsar(nuevas,ahora,random(64));
    if (hz) {
      analogWriteFreq(hz);
      analogWrite(buzzer,128);
      comienzoNota = ahora;
      sonando = true;
    }
  }
  publicar(ahora);
}

void centrar(int y, const char *texto) {
  oled.drawStr((128-oled.getStrWidth(texto))/2,y,texto);
}

void dibujar(uint32_t v) {
  unsigned estado=v&3, seg=(v>>2)&127, cancion=(v>>9)&3;
  unsigned paso=(v>>11)&3, objetivo=(v>>13)&3, puntos=v>>15;
  char linea[32];
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);
  if (estado == MENU) {
    oled.setFont(u8g2_font_7x13B_tf);
    centrar(11,"GRAND PIANO");
    oled.setFont(u8g2_font_6x10_tf);
    snprintf(linea,sizeof linea,"%u s  |  %s",seg,canciones[cancion].nombre);
    centrar(21,linea);
    centrar(31,"1:+ 2:- 3:Tema 4:Ya");
  } else if (estado == JUGANDO) {
    snprintf(linea,sizeof linea,"%s   Tecla %u",canciones[cancion].nombre,objetivo+1);
    centrar(9,linea);
    oled.drawHLine(0,12,128);
    oled.setFont(u8g2_font_7x13B_tf);
    snprintf(linea,sizeof linea,"%u s   %u pts",seg,puntos);
    centrar(28,linea);
  } else {
    oled.setFont(u8g2_font_7x13B_tf);
    snprintf(linea,sizeof linea,"%u pts en %u s",puntos,seg);
    centrar(12,linea);
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(4,28,"Volver");
    for(unsigned i=0;i<4;i++){
      int x=48+20*i;
      if (i==paso) oled.drawFrame(x-4,17,15,15);
      oled.drawGlyph(x,28,'1'+i);
    }
  }
  oled.sendBuffer();
}

void setup1() {
  Wire1.setSDA(14);
  Wire1.setSCL(15);
  delay(200);
  oled.setI2CAddress(0x3C<<1);
  oled.setBusClock(400000);
  oled.begin();
  Wire1.setTimeout(40,true);
}

void loop1() {
  static uint32_t anterior=0, ultimo=0;
  uint32_t v=pantalla.load();
  if (v!=anterior) {
    dibujar(v);
    anterior=v;
  }
  if (Serial && millis()-ultimo>=1000) {
    ultimo=millis();
    Wire1.beginTransmission(0x3C);
    Wire1.write(0);
    Wire1.write(0xE3);
    int error=Wire1.endTransmission();
    Serial.printf("Grand Piano core=%d OLED error=%d estado=%u seg=%u puntos=%u\n",
      get_core_num(),error,unsigned(v&3),unsigned((v>>2)&127),unsigned(v>>15));
  }
  delay(1);
}
