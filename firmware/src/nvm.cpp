// nvm.cpp — ver nvm.h. License: GPL-3.0

#include "nvm.h"
#include "pins_board.h"
#ifndef PLACA_ESP32   // la del ESP32 esta en nvm_esp32.cpp

#include <Arduino.h>
#include <nrf.h>
#include <string.h>

#ifndef BLE_FUERA
#include "nrf_error.h"
#include "nrf_sdm.h"
#include "nrf_soc.h"
#endif

namespace {

// ------------------------------------------------------------ por registro ---
// Con tope: una espera sin final ya colgo este aparato (ver tracks.cpp). Un borrado son ~85 ms
// como mucho segun la hoja del chip.
bool espera() {
  const uint32_t t0 = millis();
  while (!NRF_NVMC->READY)
    if (millis() - t0 > 200u) return false;
  return true;
}
bool termina(bool ok) {
  NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren;   // siempre se sale en modo lectura
  return espera() && ok;
}

#ifndef BLE_FUERA
// ---------------------------------------------------------- por SoftDevice ---
constexpr uint32_t kPagina = 4096;
constexpr size_t kTrozo = 256;        // palabras por llamada
// El SoftDevice lee el origen MIENTRAS escribe: tiene que estar en RAM y quedarse quieto.
uint32_t gTrozo[kTrozo];

// Pide la operacion y espera a VER el resultado en la propia flash. NRF_ERROR_BUSY = hay otra
// en curso (por ejemplo, Bluefruit guardando un emparejamiento).
template <typename Pide, typename Hecho>
bool conSd(Pide pide, Hecho hecho) {
  for (int intento = 0; intento < 3; intento++) {
    if (hecho()) return true;
    uint32_t t0 = millis(), err;
    while ((err = pide()) == NRF_ERROR_BUSY) {
      if (millis() - t0 > 1000u) return false;
      delay(1);
    }
    if (err != NRF_SUCCESS) return false;
    t0 = millis();
    while (millis() - t0 < 1000u) {
      if (hecho()) return true;
      delay(1);
    }
  }
  return false;
}

bool enBlanco(uint32_t dir) {
  const uint32_t *p = (const uint32_t *)dir;
  for (size_t i = 0; i < kPagina / 4; i++)
    if (p[i] != 0xFFFFFFFFu) return false;
  return true;
}

bool escribeSd(uint32_t dir, const uint32_t *p, size_t n) {
  while (n > 0) {
    const size_t k = n > kTrozo ? kTrozo : n;
    // Lo que tiene que QUEDAR: la flash solo baja bits.
    for (size_t i = 0; i < k; i++) gTrozo[i] = p[i] & ((const uint32_t *)dir)[i];
    if (!conSd([&] { return sd_flash_write((uint32_t *)dir, gTrozo, k); },
               [&] { return memcmp((const void *)dir, gTrozo, k * 4) == 0; }))
      return false;
    dir += k * 4;
    p += k;
    n -= k;
  }
  return true;
}
#endif

}  // namespace

#ifndef BLE_FUERA
bool nvmMandaSd() {
  uint8_t en = 0;
  (void)sd_softdevice_is_enabled(&en);
  return en != 0;
}
#endif

bool nvmBorra(uint32_t dir) {
#ifndef BLE_FUERA
  if (nvmMandaSd())
    return conSd([&] { return sd_flash_page_erase(dir / kPagina); }, [&] { return enBlanco(dir); });
#endif
  if (!espera()) return false;
  NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Een;
  bool ok = espera();
  if (ok) {
    NRF_NVMC->ERASEPAGE = dir;
    ok = espera();
  }
  return termina(ok);
}

bool nvmEscribe(uint32_t dir, const uint32_t *p, size_t n) {
  if (n == 0) return true;
#ifndef BLE_FUERA
  if (nvmMandaSd()) return escribeSd(dir, p, n);
#endif
  if (!espera()) return false;
  NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Wen;
  bool ok = espera();
  for (size_t i = 0; i < n && ok; i++, dir += 4) {
    *(volatile uint32_t *)dir = p[i];
    ok = espera();
  }
  return termina(ok);
}

bool nvmEscribeBytes(uint32_t dir, const void *datos, size_t n) {
  const uint8_t *d = (const uint8_t *)datos;
  const size_t enteras = n / 4;
  uint32_t w[16];
  size_t hechas = 0;
  // Por tandas pequenas: el origen puede no estar alineado.
  while (hechas < enteras) {
    const size_t k = (enteras - hechas) > 16 ? 16 : (enteras - hechas);
    memcpy(w, d + hechas * 4, k * 4);
    if (!nvmEscribe(dir + hechas * 4, w, k)) return false;
    hechas += k;
  }
  if (n % 4) {
    w[0] = 0xFFFFFFFFu;
    memcpy(w, d + enteras * 4, n % 4);
    return nvmEscribe(dir + enteras * 4, w, 1);
  }
  return true;
}
#endif  // PLACA_ESP32
