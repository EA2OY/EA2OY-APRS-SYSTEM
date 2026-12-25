// nvm.h — el UNICO sitio que borra y escribe la flash interna.
//
// POR QUE (2026-12-24): con el Bluetooth encendido, el controlador de la flash (NVMC) es del
// SoftDevice. Si el programa escribe en sus registros, el SoftDevice reinicia el chip. Cinco
// ficheros lo hacian, y el arranque del Bluetooth apunta una linea en el registro nada mas
// subir la pila: de ahi el bucle de reinicios de septiembre.
//   La causa la encontro F4LEK (github.com/remy33140/F4LEK-TECHO-APRS, src/nvm.cpp, GPL-3.0);
//   este fichero hace lo mismo que el suyo. [NO PROBADO TODAVIA EN NUESTRA PLACA]
//
// Sin Bluetooth (-DBLE_FUERA, o la pila sin arrancar) se escribe por registro, como siempre.
// License: GPL-3.0
#pragma once

#include <stddef.h>
#include <stdint.h>

// Borra la pagina de 4 KB que empieza en `dir`. false = no se pudo (o tardo demasiado).
// Donde se LEE esa direccion: en el nRF52840 es ella misma; en el ESP32, su particion.
#if defined(PLACA_LORA32_V21) || defined(PLACA_HELTEC_V3) || defined(PLACA_TBEAM)
const void *nvmPtr(uint32_t dir);
#else
inline const void *nvmPtr(uint32_t dir) { return (const void *)(uintptr_t)dir; }
#endif
bool nvmBorra(uint32_t dir);

// Escribe `n` palabras en `dir` (alineada a 4). Como manda la flash, solo baja bits: lo que
// no este borrado se mezcla. false = no se pudo.
bool nvmEscribe(uint32_t dir, const uint32_t *p, size_t n);

// Lo mismo con bytes sueltos: la ultima palabra se rellena con 0xFF.
bool nvmEscribeBytes(uint32_t dir, const void *datos, size_t n);

// true = el SoftDevice esta arriba: la flash, el azar, la temperatura y POWER son suyos.
#ifdef BLE_FUERA
inline bool nvmMandaSd() { return false; }
#else
bool nvmMandaSd();
#endif
