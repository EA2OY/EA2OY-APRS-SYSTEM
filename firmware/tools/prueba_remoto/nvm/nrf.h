#pragma once
#include <stdint.h>
// Con el SoftDevice arriba, escribir en estos registros reinicia el chip: aqui, se apunta.
void tocaRegistro(uint32_t erase);
struct Reg { uint32_t v = 0; bool borra; void operator=(uint32_t x) { v = x; tocaRegistro(borra ? x : 0); } };
struct Nvmc { uint32_t READY = 1; Reg CONFIG{0, false}; Reg ERASEPAGE{0, true}; };
extern Nvmc gN;
#define NRF_NVMC (&gN)
#define NVMC_CONFIG_WEN_Een 2
#define NVMC_CONFIG_WEN_Wen 1
#define NVMC_CONFIG_WEN_Ren 0
