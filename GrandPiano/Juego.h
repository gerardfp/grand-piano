#pragma once
#include "Canciones.h"

enum Estado { MENU, JUGANDO, FINAL };
struct Juego {
  Estado estado = MENU;
  unsigned duracion = 30, cancion = 0, puntos = 0;
  unsigned filas[3] = {}; // Superior, central e inferior
  unsigned paso = 0, nota = 0;
  uint32_t inicio = 0, inicioFallo = 0;
  bool bloqueado = false;

  unsigned segundos(uint32_t ahora) const {
    if (estado != JUGANDO) return duracion;
    unsigned usados = (ahora - inicio) / 1000;
    return usados >= duracion ? 0 : duracion - usados;
  }

  void actualizar(uint32_t ahora) {
    if (bloqueado && ahora - inicioFallo >= 500) bloqueado = false;
    if (estado == JUGANDO && !segundos(ahora)) {
      bloqueado = false;
      estado = FINAL;
      paso = 0;
    }
  }

  // Una sola decisión por grupo de pulsaciones simultáneas.
  unsigned pulsar(unsigned teclas, uint32_t ahora, unsigned azar) {
    actualizar(ahora);
    if (!teclas || bloqueado) return 0;
    bool unica = !(teclas & (teclas - 1));
    if (estado == MENU) {
      if (teclas == 1 && duracion < 120) duracion += 10;
      if (teclas == 2 && duracion > 10) duracion -= 10;
      if (teclas == 4) cancion = (cancion + 1) % numCanciones;
      if (teclas == 8) {
        inicio = ahora;
        puntos = nota = paso = 0;
        // Seis bits aleatorios, dos por fila.
        for (unsigned f=0; f<3; ++f) filas[f] = (azar >> (2*f)) & 3;
        estado = JUGANDO;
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
