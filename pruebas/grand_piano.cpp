#include "../GrandPiano/Juego.h"
#include <cassert>
#include <initializer_list>
int main() {
  Juego config;
  Botones teclas;
  auto muestra=[&](unsigned mask,unsigned t) {
    unsigned nuevos=teclas.flancos(mask,t);
    config.pulsar(teclas.combinar(nuevos,config.menu==PRINCIPAL),t,0);
  };
  muestra(2,0); muestra(2,5);
  muestra(3,60); muestra(3,65);
  muestra(0,80); muestra(0,85);
  assert(config.menu==CONFIG && config.duracion==30);
  config.pulsar(1,0,0);
  config.pulsar(1,0,0);
  assert(config.menu==RANKING && config.puestoVisible==4);
  config.pulsar(2,0,0);
  assert(config.puestoVisible==0);
  config.pulsar(8,0,0);
  config.pulsar(2,0,0);
  assert(config.menu==VOLUMEN && config.potencia()==128);
  for(unsigned i=0;i<6;i++) config.pulsar(1,0,0);
  assert(!config.potencia() && !config.guardar);
  config.pulsar(8,0,0);
  assert(config.guardar && config.menu==CONFIG);
  config.pulsar(8,0,0);
  muestra(1,100); muestra(1,105); muestra(0,110); muestra(0,115);
  assert(config.duracion==40 && config.menu==PRINCIPAL);
  Juego tiempos;
  for (unsigned d=10;d<=120;d+=10) {
    tiempos.duracion=d;
    tiempos.pulsar(8,0,0);
    tiempos.puntos=130-d;
    tiempos.actualizar(d*1000);
    assert(tiempos.estado==INICIALES);
    for(int k=0;k<4;k++) tiempos.pulsar(8,0,0);
    for(int k=0;k<4;k++) tiempos.pulsar(1<<k,0,0);
  }
  for (unsigned d=10;d<=120;d+=10) {
    tiempos.duracion=d;
    tiempos.pulsar(3,0,0);
    tiempos.pulsar(1,0,0);
    assert(tiempos.visible().top[0].puntos==130-d && !tiempos.visible().top[1].puntos);
    for (unsigned i=1;i<=12;i++) {
      tiempos.pulsar(2,0,0);
      tiempos.pulsar(4,0,0);
      unsigned esperado=(d-10+i*10)%120+10;
      assert(tiempos.tiempoVisible==esperado && tiempos.puestoVisible==0);
      assert(tiempos.visible().top[0].puntos==130-esperado);
      assert(tiempos.duracion==d);
    }
    tiempos.pulsar(8,0,0);
    tiempos.pulsar(8,0,0);
  }
  Juego r;
  r.pulsar(8,0,0);
  r.actualizar(30000);
  assert(r.estado==JUGANDO && r.segundos(30000)==30);
  Juego espera;
  espera.pulsar(8,0,0);
  espera.pulsar(2,45000,0);
  assert(espera.bloqueado && espera.segundos(45000)==30);
  espera.pulsar(1,60000,0);
  assert(espera.puntos==1 && espera.segundos(60999)==30);
  espera.pulsar(2,61000,0);
  assert(espera.bloqueado && espera.segundos(61000)==29);
  espera.actualizar(90000);
  assert(espera.estado==INICIALES);
  for(unsigned p : {4u,2u,7u,9u,3u,5u,3u}) {
    r.estado=JUGANDO;
    r.puntos=p;
    r.pulsar(8,30000,0);
    assert(!r.paso);
    if (r.estado==INICIALES) for(int k=0;k<4;k++) r.pulsar(8,0,0);
    assert(r.estado==FINAL && r.tabla().valida());
  }
  assert(r.tabla().top[0].puntos==9 && r.tabla().top[2].puntos==5 && r.tabla().top[4].puntos==3);
  assert(r.tabla().puesto(3)==5);
  r.tabla().firma=0;
  assert(!r.tabla().valida());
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
    assert(j.segundos(t+10519)==1);
    j.actualizar(t+10520);
    if (i<5) {
      assert(j.estado==INICIALES);
      j.pulsar(8,0,0);
      j.pulsar(1,0,0);
      assert(!j.paso);
      j.pulsar(2,0,0);
      for(int k=0;k<26;k++) j.pulsar(4,0,0);
      for(int k=0;k<3;k++) j.pulsar(8,0,0);
      assert(!j.guardar && j.estado==INICIALES);
      j.pulsar(8,0,0);
      assert(j.guardar && j.tabla().valida());
      const Marca &m=j.tabla().top[i];
      assert(m.puntos==96 && m.nombre[0]=='B' && m.nombre[1]=='B' && m.nombre[2]=='A');
      j.guardar=false;
    }
    assert(j.estado==FINAL && j.puntos==96);
    assert(j.segundos(t+10520)==j.duracion);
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
