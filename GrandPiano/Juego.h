#pragma once
#include "Canciones.h"

enum Estado { MENU, JUGANDO, FINAL, INICIALES };

struct Marca {
  uint32_t puntos = 0;
  char nombre[4] = "AAA";
};

struct Tabla {
  uint32_t firma = 0x47503501;
  Marca top[5];

  bool valida() const {
    if (firma != 0x47503501) return false;
    for (unsigned i=0;i<5;i++) {
      if (i && top[i].puntos > top[i-1].puntos) return false;
      if (top[i].nombre[3]) return false;
      for (unsigned k=0;k<3;k++)
        if (top[i].nombre[k]<'A' || top[i].nombre[k]>'Z') return false;
    }
    return true;
  }

  unsigned puesto(unsigned puntos) const {
    unsigned i=0;
    while (i<5 && top[i].puntos>=puntos) ++i;
    return i;
  }
};

enum Menu { PRINCIPAL, CONFIG, RANKING, VOLUMEN };

struct Juego {
  Menu menu=PRINCIPAL;
  unsigned puestoVisible=0;
  uint32_t volumen=5, volumenAnterior=5;

  unsigned potencia() const {
    const unsigned niveles[]={0,4,10,24,52,128};
    return niveles[volumen];
  }

  unsigned configurar(unsigned teclas) {
    if (teclas==8) {
      if (menu==VOLUMEN && volumen!=volumenAnterior) guardar=true;
      menu=menu==CONFIG ? PRINCIPAL : CONFIG;
    } else if (menu==CONFIG) {
      if (teclas==1) { menu=RANKING; puestoVisible=0; tiempoVisible=duracion; }
      if (teclas==2) { menu=VOLUMEN; volumenAnterior=volumen; }
    } else if (menu==RANKING) {
      if (teclas==4) { tiempoVisible=tiempoVisible%120+10; puestoVisible=0; }
      if (teclas==1) puestoVisible=(puestoVisible+4)%5;
      if (teclas==2) puestoVisible=(puestoVisible+1)%5;
    } else if (menu==VOLUMEN) {
      if (teclas==1 && volumen) --volumen;
      if (teclas==2 && volumen<5) ++volumen;
      if (teclas==1 || teclas==2) return 660;
    }
    return 0;
  }

  Tabla tablas[12];
  unsigned tiempoVisible=30;
  Tabla &tabla() { return tablas[duracion/10-1]; }
  const Tabla &visible() {
    return menu==RANKING ? tablas[tiempoVisible/10-1] : tabla();
  }
  Marca nueva;
  bool guardar = false;
  Estado estado = MENU;
  unsigned duracion = 30, cancion = 0, puntos = 0;
  unsigned filas[3] = {}; // Superior, central e inferior
  unsigned paso = 0, nota = 0;
  uint32_t inicio = 0, inicioFallo = 0;
  bool bloqueado = false;

  unsigned segundos(uint32_t ahora) const {
    if (estado != JUGANDO || puntos == 0) return duracion;
    unsigned usados = (ahora - inicio) / 1000;
    return usados >= duracion ? 0 : duracion - usados;
  }

  void actualizar(uint32_t ahora) {
    if (bloqueado && ahora - inicioFallo >= 500) bloqueado = false;
    if (estado == JUGANDO && !segundos(ahora)) {
      bloqueado = false;
      nueva = Marca{};
      nueva.puntos = puntos;
      estado = tabla().puesto(puntos)<5 ? INICIALES : FINAL;
      paso = 0;
    }
  }

  // Una sola decisión por grupo de pulsaciones simultáneas.
  unsigned pulsar(unsigned teclas, uint32_t ahora, unsigned azar) {
    Estado previo = estado;
    actualizar(ahora);
    if (previo != estado) return 0;
    if (!teclas || bloqueado) return 0;
    bool unica = !(teclas & (teclas - 1));
    if (estado == MENU) {
      if (menu!=PRINCIPAL) return configurar(teclas);
      if (teclas==3) menu=CONFIG;
      if (teclas == 1 && duracion < 120) duracion += 10;
      if (teclas == 2 && duracion > 10) duracion -= 10;
      if (teclas == 4) cancion = (cancion + 1) % numCanciones;
      if (teclas == 8) {
        puntos = nota = paso = 0;
        // Seis bits aleatorios, dos por fila.
        for (unsigned f=0; f<3; ++f) filas[f] = (azar >> (2*f)) & 3;
        estado = JUGANDO;
      }
      return 0;
    }
    if (estado == INICIALES) {
      if (teclas == 8) {
        if (++paso == 4) {
          unsigned pos = tabla().puesto(puntos);
          for (unsigned i=4;i>pos;--i) tabla().top[i]=tabla().top[i-1];
          tabla().top[pos]=nueva;
          guardar=true;
          estado=FINAL;
          paso=0;
        }
      } else {
        paso=0;
        for (unsigned i=0;i<3;i++) if (teclas==(1u<<i)) {
          char &letra=nueva.nombre[i];
          letra=letra=='Z' ? 'A' : letra+1;
        }
      }
      return 0;
    }
    if (estado == FINAL) {
      if (teclas == (1u << paso)) ++paso;
      else paso = teclas == 1 ? 1 : 0;
      if (paso == 4) {
        estado = MENU;
        paso = puntos = 0;
      }
      return 0;
    }
    unsigned hz = canciones[cancion].hz[nota];
    if (unica && teclas == (1u << filas[2])) {
      nota = (nota + 1) % 32;
      if (puntos == 0) inicio = ahora;
      ++puntos;
      filas[2] = filas[1];
      filas[1] = filas[0];
      filas[0] = azar & 3;
    } else {
      inicioFallo = ahora;
      bloqueado = true;
    }
    return hz;
  }
};

struct Botones {
  // En el menú principal espera a soltar + o - por si forman un acorde.
  unsigned pendiente=0;
  unsigned combinar(unsigned nuevos, bool principal) {
    if (!principal || (nuevos & ~3u)) {
      pendiente=0;
      return nuevos;
    }
    if (nuevos && estable==3) {
      pendiente=0;
      return 3;
    }
    unsigned suelta=pendiente & ~estable;
    pendiente=(pendiente & estable) | nuevos;
    return suelta;
  }
  unsigned lectura = 0, estable = 0;
  uint32_t cambio[4] = {};
  unsigned flancos(unsigned muestra, uint32_t ahora) {
    unsigned nuevos = 0;
    for (unsigned i=0; i<4; ++i) {
      unsigned bit = 1u << i;
      if ((lectura ^ muestra) & bit) cambio[i] = ahora;
      if (((estable ^ muestra) & bit) && ahora - cambio[i] >= 4) {
        estable ^= bit;
        nuevos |= estable & bit;
      }
    }
    lectura = muestra;
    return nuevos;
  }
};
