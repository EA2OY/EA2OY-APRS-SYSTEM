// perro.h — el VIGILANTE del nodo (watchdog del nRF52840).
//
// PARA QUE: si el programa se queda atascado (un bus que no contesta, una espera sin
// final), el nodo del monte se quedaba mudo hasta que alguien subiera. Ahora el propio
// chip lo reinicia si el bucle deja de "dar de comer al perro" durante kPerroSegs.
//
// REGLAS:
//   - Se arranca AL FINAL de setup() (perroArranca). Una vez en marcha NO se puede parar:
//     sobrevive incluso a un reinicio suave. Por eso setup() llama a perroCome() al empezar.
//   - El cargador UF2 de Adafruit le da de comer mientras esta en marcha (leido en su
//     `bootloader.c`), asi que `dfu` no se ve afectado.
//   - Cuenta solo con la CPU despierta (PAUSE en SLEEP y con el depurador). Ojo: en reposo
//     se PARA, no vuelve a cero, y los ratitos despierto se suman. Por eso
//     `rtcSleepBlocks` le da de comer en cada bloque. En System OFF no corre.
//   - Se le da de comer en el bucle y alrededor de cada transmision. NO se le da de comer
//     dentro de una interrupcion: eso lo volveria inutil (seguiria comiendo con el
//     programa colgado).
//
// POR QUE ES SOLO CABECERA: hay bancos de prueba que enlazan unos pocos .cpp sueltos.
// License: GPL-3.0

#pragma once

#include <stdint.h>
#include "pins_board.h"

#ifdef PLACA_ESP32
#include <esp_task_wdt.h>
constexpr uint32_t kPerroSegs = 120;
// El vigilante del ESP32 no sobrevive al reinicio: esta en marcha si esta tarea esta apuntada.
inline bool perroEnMarcha() { return esp_task_wdt_status(nullptr) == ESP_OK; }
inline void perroCome() {
  if (perroEnMarcha()) esp_task_wdt_reset();
}
inline void perroArranca() {
  esp_task_wdt_init(kPerroSegs, true);
  esp_task_wdt_add(nullptr);
}
#else
#include <nrf.h>

// Lo mas largo que el nodo puede tardar SIN comer es una transmision que no termina:
// RadioLib la corta a 5 veces su duracion (~45 s en SF12 con la trama mas larga).
constexpr uint32_t kPerroSegs = 120;

inline bool perroEnMarcha() { return (NRF_WDT->RUNSTATUS & 1u) != 0; }

inline void perroCome() {
  if (!perroEnMarcha()) return;
  // Si lo dejo en marcha otro programa puede tener mas canales: se atienden todos.
  for (uint8_t i = 0; i < 8; i++) NRF_WDT->RR[i] = 0x6E524635UL;
}

inline void perroArranca() {
  if (perroEnMarcha()) {
    perroCome();
    return;
  }
  NRF_WDT->CONFIG = 0;                          // pausa en reposo y con depurador
  NRF_WDT->CRV = kPerroSegs * 32768UL - 1UL;    // reloj de 32768 Hz
  NRF_WDT->RREN = 1UL;                          // un solo canal
  NRF_WDT->TASKS_START = 1UL;
}
#endif
