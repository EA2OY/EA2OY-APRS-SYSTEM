// nvm_esp32.cpp — la misma memoria de paginas de nvm.h, en una particion del ESP32.
// El resto del firmware sigue hablando de 0xC8000..0xE9FFF, como en el nRF52840; aqui esas
// direcciones caen en la particion "nodo" (particiones_*.csv). License: GPL-3.0
#include "pins_board.h"

#ifdef PLACA_ESP32
#include "nvm.h"

#include <esp_partition.h>
#include <string.h>

namespace {
constexpr uint32_t kBase = 0xC8000, kFin = 0xEA000, kPagina = 4096;
const esp_partition_t *gPart = nullptr;
const uint8_t *gMapa = nullptr;

bool lista() {
  static bool mirado = false;
  if (!mirado) {
    mirado = true;
    gPart = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "nodo");
    spi_flash_mmap_handle_t h;
    const void *p = nullptr;
    if (gPart && gPart->size >= kFin - kBase &&
        esp_partition_mmap(gPart, 0, kFin - kBase, SPI_FLASH_MMAP_DATA, &p, &h) == ESP_OK)
      gMapa = (const uint8_t *)p;
  }
  return gMapa != nullptr;
}
bool dentro(uint32_t dir, size_t n) { return dir >= kBase && dir < kFin && n <= kFin - dir; }
}  // namespace

const void *nvmPtr(uint32_t dir) {
  // Sin particion (grabacion a medias) se lee "borrado": valores de fabrica, y guardar falla.
  static uint8_t vacia[kPagina];
  if (lista() && dentro(dir, 1)) return gMapa + (dir - kBase);
  memset(vacia, 0xFF, sizeof(vacia));
  return vacia + dir % kPagina;
}

bool nvmBorra(uint32_t dir) {
  dir -= dir % kPagina;
  return lista() && dentro(dir, kPagina) &&
         esp_partition_erase_range(gPart, dir - kBase, kPagina) == ESP_OK;
}

bool nvmEscribeBytes(uint32_t dir, const void *datos, size_t n) {
  if (n == 0) return true;
  return lista() && dentro(dir, n) &&
         esp_partition_write(gPart, dir - kBase, datos, n) == ESP_OK;
}

bool nvmEscribe(uint32_t dir, const uint32_t *p, size_t n) { return nvmEscribeBytes(dir, p, n * 4); }
#endif
