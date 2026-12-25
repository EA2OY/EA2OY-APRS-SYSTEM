// chip.h — diferencias entre los dos chips que soporta el firmware (nRF52840 y ESP32).
// License: GPL-3.0
#pragma once
#include "pins_board.h"

#ifdef PLACA_ESP32
#include <esp_system.h>
#include <esp_sleep.h>
#define ISR_RAM IRAM_ATTR   // las interrupciones saltan tambien mientras se graba la flash
[[noreturn]] inline void NVIC_SystemReset() { esp_restart(); while (true) {} }
#else
#include <nrf.h>
#define ISR_RAM
#endif

#ifndef LED_ENCENDIDO
#define LED_ENCENDIDO HIGH
#endif

// Por que se reinicio el nodo, en una palabra. `crudo`: el numero que da el chip.
inline const char *motivoReinicio(uint32_t *crudo = nullptr) {
#ifdef PLACA_ESP32
  const esp_reset_reason_t r = esp_reset_reason();
  if (crudo) *crudo = (uint32_t)r;
  switch (r) {
    case ESP_RST_POWERON: return "encendido";
    case ESP_RST_EXT: return "pin";
    case ESP_RST_SW: return "soft";
    case ESP_RST_PANIC: return "fallo";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "watchdog";
    case ESP_RST_DEEPSLEEP: return "dormido";
    case ESP_RST_BROWNOUT: return "tension";
    default: return "?";
  }
#else
  // La copia del core: el registro ya esta borrado cuando llegamos aqui.
  const uint32_t r = readResetReason();
  if (crudo) *crudo = r;
  if (r & POWER_RESETREAS_OFF_Msk) return "systemoff";
  if (r & POWER_RESETREAS_LPCOMP_Msk) return "lpcomp";
  if (r & POWER_RESETREAS_DOG_Msk) return "watchdog";
  if (r & POWER_RESETREAS_RESETPIN_Msk) return "pin";
  if (r & POWER_RESETREAS_SREQ_Msk) return "soft";
  if (r & POWER_RESETREAS_VBUS_Msk) return "usb";
  return "?";
#endif
}
