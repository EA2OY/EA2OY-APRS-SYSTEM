// SoftDevice de mentira para prueba_nvm.cpp: asincrono, y se queja si le tocan la flash.
#pragma once
#include <stdint.h>
#include <stddef.h>
#define NRF_SUCCESS 0u
#define NRF_ERROR_BUSY 17u
uint32_t sd_softdevice_is_enabled(uint8_t *e);
uint32_t sd_flash_page_erase(uint32_t pagina);
uint32_t sd_flash_write(uint32_t *dir, const uint32_t *p, uint32_t n);
