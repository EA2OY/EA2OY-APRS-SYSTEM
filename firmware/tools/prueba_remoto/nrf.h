// Los registros del nRF52840 que tocan store.cpp, flog.cpp, lastpos.cpp y remoto.cpp. La flash es
// memoria del PC puesta en LAS MISMAS direcciones (ver nodo.cpp), con sus reglas: borrar pone 0xFF.
#pragma once
#include <stdint.h>
#include <string.h>
struct Borrador { void operator=(uint32_t dir) { memset((void *)(uintptr_t)dir, 0xFF, 0x1000); } };
struct Uno { void operator=(uint32_t) {} operator uint32_t() const { return 1; } };
struct Azar { operator uint32_t() const; };
struct FNvmc { uint32_t READY = 1, CONFIG = 0; Borrador ERASEPAGE; };
struct FRng { uint32_t CONFIG, TASKS_START, TASKS_STOP; Uno EVENTS_VALRDY; Azar VALUE; };
struct FPower { uint32_t RESETREAS = 0, GPREGRET2 = 0; struct { uint32_t POWER; } RAM[9]; };
extern FNvmc gNvmc; extern FRng gRng; extern FPower gPower;
#define NRF_NVMC (&gNvmc)
#define NRF_RNG (&gRng)
#define NRF_POWER (&gPower)
#define NVMC_CONFIG_WEN_Een 2
#define NVMC_CONFIG_WEN_Wen 1
#define NVMC_CONFIG_WEN_Ren 0
#define POWER_RESETREAS_OFF_Msk 1
#define POWER_RESETREAS_LPCOMP_Msk 2
#define POWER_RESETREAS_DOG_Msk 4
#define POWER_RESETREAS_RESETPIN_Msk 8
#define POWER_RESETREAS_SREQ_Msk 16
#define POWER_RESETREAS_VBUS_Msk 32
struct FWdt { uint32_t RUNSTATUS, RR[8], CONFIG, CRV, RREN, TASKS_START; };
extern FWdt gWdt;
#define NRF_WDT (&gWdt)
#ifndef PLACA_ESP32
void NVIC_SystemReset();
#endif
