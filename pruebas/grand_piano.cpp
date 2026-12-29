#include "../GrandPiano/Juego.h"
#include <cassert>
int main() {
  Botones b;
  assert(!b.flancos(1,0) && !b.flancos(0,2));
  assert(!b.flancos(1,3) && b.flancos(1,7)==1 && !b.flancos(1,500));
  Juego j;
  for(int i=0;i<20;i++) j.pulsar(1,0,0);
  assert(j.duracion==120);
  for(int i=0;i<20;i++) j.pulsar(2,0,0);
  assert(j.duracion==10);
  for(unsigned i=0;i<numCanciones;i++){
    uint32_t t=0xffffff00u;
    j.pulsar(8,t,36);
    assert(j.estado==JUGANDO && j.filas[0]==0 && j.filas[1]==1 && j.filas[2]==2);
    assert(j.pulsar(1,t+20,0)==canciones[i].hz[0] && !j.puntos);
    assert(j.bloqueado && !j.pulsar(15,t+40,0));
    assert(!j.pulsar(4,t+519,0) && !j.puntos && !j.nota);
    j.actualizar(t+520);
    assert(!j.bloqueado);
    for(unsigned a=0;a<96;a++){
      unsigned o=j.filas[2], medio=j.filas[1], arriba=j.filas[0];
      assert(j.pulsar(1u<<o,t+520+a*90,a)==canciones[i].hz[a%32]);
      assert(j.puntos==a+1 && j.filas[2]==medio && j.filas[1]==arriba && j.filas[0]==a%4);
    }
    assert(j.segundos(t+9999)==1);
    j.actualizar(t+10000);
    assert(j.estado==FINAL && j.puntos==96);
    assert(j.segundos(t+10000)==j.duracion);
    j.pulsar(1,0,0); j.pulsar(4,0,0);
    assert(j.paso==0 && j.estado==FINAL);
    for(int k=0;k<4;k++) j.pulsar(1<<k,0,0);
    assert(j.estado==MENU && !j.puntos && j.duracion==10 && j.cancion==i);
    j.pulsar(4,0,0);
  }
  assert(j.cancion==0);
  for(unsigned seed=0;seed<64;seed++){
    Juego partida;
    partida.pulsar(8,0,seed);
    unsigned abajo=seed/16;
    partida.pulsar(1u<<((abajo+1)%4),10,23);
    assert(!partida.puntos && partida.filas[2]==abajo);
    assert(!partida.pulsar(1u<<abajo,509,seed));
    assert(partida.pulsar(1u<<abajo,510,seed)==canciones[0].hz[0]);
    assert(partida.puntos==1 && partida.filas[2]==(seed/4)%4);
    assert(partida.filas[1]==seed%4 && partida.filas[0]==seed%4);
  }
}
