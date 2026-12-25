// Para igate_red.cpp en el PC: reloj y esperas de verdad en vez de las del nodo de mentira.
#pragma once
#include <Arduino.h>
#include <chrono>
#include <thread>
inline uint32_t msReales() {
  static const auto t0 = std::chrono::steady_clock::now();
  return 1000u + (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
}
inline void duermeReal(uint32_t ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
#define millis msReales
#define delay duermeReal
