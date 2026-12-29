#pragma once
#include <stdint.h>

// Melodías originales. Una pulsación avanza una nota, sin tempo fijo.
struct Cancion {
  const char *nombre;
  uint16_t hz[32];
};

constexpr Cancion canciones[] = {
  {"Cometa", {
    659,784,988,1175,1047,988,784,880,
    698,880,1047,1319,1175,1047,880,784,
    659,784,988,1319,1568,1319,1175,988,
    1047,880,784,698,659,587,784,523}},
  {"Marea", {
    587,880,1047,988,880,698,784,880,
    659,784,988,1175,1047,880,784,659,
    587,698,880,1047,1319,1175,880,1047,
    988,784,659,698,880,659,523,587}},
  {"Chispa", {
    784,932,1047,784,1245,1175,1047,932,
    698,784,1047,698,1175,1047,932,784,
    932,1175,1397,1245,1175,932,1047,784,
    698,932,784,622,587,698,932,784}}
};
constexpr unsigned numCanciones = sizeof(canciones)/sizeof(canciones[0]);
