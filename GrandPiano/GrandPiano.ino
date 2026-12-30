#include <atomic>
#include <EEPROM.h>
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
std::atomic<uint32_t> puntosRecord{0};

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

// Tres letras de cinco bits y hasta 17 bits de puntuación.
uint32_t codificar(const Marca &m) {
  return (m.puntos<<15) | ((m.nombre[2]-'A')<<10) |
         ((m.nombre[1]-'A')<<5) | (m.nombre[0]-'A');
}
std::atomic<uint32_t> marcas[5]{};
void publicarTabla() {
  for (unsigned i=0;i<5;i++) marcas[i].store(codificar(juego.visible().top[i]));
}

void publicar(uint32_t ahora) {
  static const Tabla *anterior=nullptr;
  if (anterior!=&juego.visible()) {
    publicarTabla();
    anterior=&juego.visible();
  }
  // Instantánea atómica compartida con la OLED.
  uint32_t vista = juego.estado | (juego.segundos(ahora)<<2) |
    (juego.cancion<<9) | (juego.paso<<11) | (juego.filas[2]<<13) |
    (juego.puntos<<15);
  if (juego.estado==MENU) {
    // En el menú reutilizamos los campos de paso y puntos.
    unsigned valor=juego.menu==VOLUMEN ? juego.volumen : juego.puestoVisible;
    unsigned tiempo=juego.menu==RANKING ? juego.tiempoVisible : juego.duracion;
    vista=MENU | (tiempo<<2) | (juego.cancion<<9) |
          (juego.menu<<11) | (valor<<15);
  }
  if (juego.estado == INICIALES) {
    puntosRecord.store(juego.puntos);
    pantalla.store(INICIALES | (juego.paso<<2) |
      (juego.tabla().puesto(juego.puntos)<<4) | ((codificar(juego.nueva)&32767)<<7));
    static uint32_t ultimo=0;
    if (ahora-ultimo<25) return;
    ultimo=ahora;
    for (unsigned i=0;i<12;i++)
      leds.setPixelColor(i,leds.ColorHSV(uint16_t(i*65536u/12-ahora*24)));
    leds.show();
    return;
  }
  if (juego.estado == FINAL) {
    static uint32_t inicioFinal;
    if ((pantalla.load()&3)!=FINAL) inicioFinal=ahora;
    unsigned n=0;
    while (n<5 && juego.tabla().top[n].puntos) ++n;
    unsigned turno=((ahora-inicioFinal)/2000)%(n+1);
    vista=(vista & ~((3u<<9)|(3u<<13))) | ((turno&3)<<9) | ((turno>>2)<<13);
  }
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

constexpr unsigned baseTablas=sizeof(Tabla)+sizeof(juego.volumen);
static_assert(baseTablas+sizeof(juego.tablas)<=4096,"EEPROM llena");

void setup() {
  Serial.begin(115200);
  for (int i=0;i<4;i++) pinMode(pinesTeclas[i],INPUT_PULLUP);
  pinMode(buzzer,OUTPUT);
  analogWriteRange(255);
  analogWrite(buzzer,0);
  leds.begin();
  leds.setBrightness(40);
  // Conservar las direcciones del volumen y las doce tablas.
  EEPROM.begin(baseTablas+sizeof(juego.tablas));
  EEPROM.get(sizeof(Tabla),juego.volumen);
  if (juego.volumen>5) juego.volumen=5;
  // Borrar solo la clasificación global retirada, una vez.
  bool borrar=false;
  for (unsigned i=0;i<sizeof(Tabla);++i) {
    if (EEPROM.read(i)!=0xFF) {
      EEPROM.write(i,0xFF);
      borrar=true;
    }
  }
  if (borrar) EEPROM.commit();
  EEPROM.get(baseTablas,juego.tablas);
  for (Tabla &t : juego.tablas) if (!t.valida()) t=Tabla{};
  randomSeed(rp2040.hwrand32());
  publicar(millis());
}

void loop() {
  uint32_t ahora = millis();
  unsigned lectura = 0;
  for (unsigned i=0;i<4;i++) if (!digitalRead(pinesTeclas[i])) lectura |= 1u<<i;
  Estado previo=juego.estado;
  juego.actualizar(ahora);
  // Consumir también las pulsaciones iniciadas al final del bloqueo.
  static unsigned ignoradas = 0;
  ignoradas &= lectura;
  if (juego.bloqueado || previo!=juego.estado) ignoradas |= lectura;
  unsigned nuevas = botones.flancos(lectura,ahora) & ~ignoradas;
  nuevas=botones.combinar(nuevas,juego.estado==MENU && juego.menu==PRINCIPAL);
  bool prueba=juego.menu==VOLUMEN;
  if (sonando && ((!prueba && juego.estado!=JUGANDO) ||
                  ahora-comienzoNota >= (prueba ? 140u : 230u))) {
    analogWrite(buzzer,0);
    sonando = false;
  }
  if (nuevas) {
    unsigned hz = juego.pulsar(nuevas,ahora,random(64));
    if (prueba && (!juego.volumen || juego.menu!=VOLUMEN)) {
      analogWrite(buzzer,0);
      sonando=false;
    }
    if (hz && juego.volumen) {
      analogWriteFreq(hz);
      analogWrite(buzzer,juego.potencia());
      comienzoNota = ahora;
      sonando = true;
    }
  }
  if (juego.guardar) {
    EEPROM.put(baseTablas,juego.tablas);
    EEPROM.put(sizeof(Tabla),juego.volumen);
    if (EEPROM.commit()) {
      publicarTabla();
      juego.guardar=false;
    }
  }
  publicar(ahora);
}

void centrar(int y, const char *texto) {
  oled.drawStr((128-oled.getStrWidth(texto))/2,y,texto);
}

void textoMarca(char *linea, size_t tam, unsigned puesto) {
  uint32_t m=marcas[puesto-1].load();
  if (!m) snprintf(linea,tam,"#%u  ---",puesto);
  else snprintf(linea,tam,"#%u %c%c%c %u pts",puesto,'A'+(m&31),
                'A'+((m>>5)&31),'A'+((m>>10)&31),unsigned(m>>15));
}

void dibujar(uint32_t v) {
  unsigned estado=v&3, seg=(v>>2)&127, cancion=(v>>9)&3;
  unsigned paso=(v>>11)&3, objetivo=(v>>13)&3, puntos=v>>15;
  char linea[32];
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);
  if (estado == INICIALES) {
    snprintf(linea,sizeof linea,"TOP %u   %u pts",1+((v>>4)&7),unsigned(puntosRecord.load()));
    centrar(8,linea);
    oled.setFont(u8g2_font_7x13B_tf);
    for (unsigned i=0;i<3;i++) oled.drawGlyph(12+24*i,21,'A'+((v>>(7+5*i))&31));
    oled.setFont(u8g2_font_6x10_tf);
    snprintf(linea,sizeof linea,"4: OK %u/4",(v>>2)&3);
    for (unsigned i=0;i<3;i++) oled.drawGlyph(12+24*i,31,'1'+i);
    oled.drawStr(74,31,linea);
  } else if (estado==MENU && paso==CONFIG) {
    centrar(9,"CONFIGURACION");
    centrar(20,"1:Ranking  2:Volumen");
    centrar(31,"4:Volver");
  } else if (estado==MENU && paso==RANKING) {
    snprintf(linea,sizeof linea,"TOP 5  %u s",seg);
    centrar(8,linea);
    textoMarca(linea,sizeof linea,puntos+1);
    oled.setFont(u8g2_font_7x13B_tf);
    centrar(21,linea);
    oled.setFont(u8g2_font_6x10_tf);
    centrar(31,"1:< 2:> 3:+10s 4:Sal");
  } else if (estado==MENU && paso==VOLUMEN) {
    snprintf(linea,sizeof linea,"VOLUMEN %u/5",puntos);
    centrar(9,linea);
    for (unsigned i=0;i<5;i++) {
      oled.drawFrame(15+20*i,12,18,8);
      if (i<puntos) oled.drawBox(17+20*i,14,14,4);
    }
    centrar(31,"1:-  2:+  4:Guardar");
  } else if (estado == MENU) {
    centrar(10,"GRAND PIANO  1+2:Cfg");
    snprintf(linea,sizeof linea,"%u s  |  %s",seg,canciones[cancion].nombre);
    centrar(21,linea);
    centrar(31,"1:+ 2:- 3:Tema 4:Ya");
  } else if (estado == JUGANDO) {
    oled.setFont(u8g2_font_9x18B_tf);
    snprintf(linea,sizeof linea,"%us  %u pts",seg,puntos);
    centrar(22,linea);
  } else {
    oled.setFont(u8g2_font_7x13B_tf);
    snprintf(linea,sizeof linea,"%u pts en %u s",puntos,seg);
    // En FINAL los bits de canción y objetivo indican el puesto mostrado.
    unsigned turno=cancion+4*objetivo;
    if (turno && turno<=5) {
      textoMarca(linea,sizeof linea,turno);
    }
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
