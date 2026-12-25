// bateria.h — lectura del ADC de la bateria y paso de tension a porcentaje.
// Un solo sitio: antes la lectura estaba escrita dos veces (sensors.cpp y power.cpp) y el
// porcentaje otras dos (OLED y tinta). License: GPL-3.0
#pragma once

#include <Arduino.h>
#include <stdint.h>

#include "pins_board.h"
#include "placa_esp32.h"

// Tension de la bateria en mV, media de varias lecturas. `divisor` = lo que reparte el divisor.
//
// T-ECHO / T-ECHO PLUS: 40 us por lectura y 12 bits. El divisor es de 2 x 1 MOhm y con los
// 3 us de fabrica el ADC no llega a cargarse: marca de menos. F4LEK, con esto mismo, midio
// 3,75 V contra 3,77 V del polimetro.
//
// FAKETEC: SE QUEDA COMO ESTABA, a proposito. Sus cortes de sueno (3,4 y 3,5 V, "NO CAMBIAR")
// estan elegidos con esta lectura; si pasara a marcar mas, el nodo se dormiria con la bateria
// mas baja que hoy. Cambiarlo pide antes un polimetro.
inline float bateriaLeeMv(uint32_t pin, float divisor) {
#ifdef PLACA_ESP32
  (void)pin;
  (void)divisor;
  return placaBateriaMv();
#else
  uint32_t suma = 0;
#if defined(FAKETEC_BOARD_TECHO)
  constexpr int kLecturas = 16;
  analogReadResolution(12);
  analogSampleTime(40);
  for (int i = 0; i < kLecturas; i++) suma += analogRead(pin);
  analogSampleTime(3);
  analogReadResolution(10);
  return (float)suma / kLecturas / 4095.0f * 3000.0f * divisor;
#else
  for (int i = 0; i < 8; i++) suma += analogRead(pin);  // 10 bits, 0..3,0 V
  return (float)(suma / 8) / 1023.0f * 3000.0f * divisor;
#endif
#endif
}

// Porcentaje (0..100) segun la descarga real de una LiPo, no una recta: la recta de 3,0 a
// 4,2 V decia un 16 % justo cuando el nodo se dormia. El 0 % es el corte (`sleepCutMv`).
// La tabla (de 100 % a 0 %, de 10 en 10) es la de Meshtastic para estas celdas.
inline int bateriaPorcentaje(float voltios, int corteMv) {
  static constexpr uint16_t kCurva[11] = {4190, 4050, 3990, 3890, 3800, 3720,
                                          3630, 3580, 3530, 3440, 3100};
  auto curva = [](float mv) -> float {
    if (mv >= kCurva[0]) return 100.0f;
    for (int i = 0; i < 10; i++) {
      if (mv >= kCurva[i + 1]) {
        return 90.0f - 10.0f * i +
               10.0f * (mv - kCurva[i + 1]) / (float)(kCurva[i] - kCurva[i + 1]);
      }
    }
    return 0.0f;
  };
  const float mv = voltios * 1000.0f;
  if (mv <= (float)corteMv) return 0;
  const float cero = curva((float)corteMv);
  if (cero >= 100.0f) return 100;  // corte puesto por encima de la curva: no hay escala
  const int p = (int)((curva(mv) - cero) / (100.0f - cero) * 100.0f + 0.5f);
  return p < 0 ? 0 : (p > 100 ? 100 : p);
}
