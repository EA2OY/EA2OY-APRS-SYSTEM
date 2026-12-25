// Lo justo del ESP32 para compilar en el PC placa_esp32.cpp, nvm_esp32.cpp y radio.cpp (SX1278).
#pragma once
#include <stdint.h>
#include <string.h>
#define IRAM_ATTR
#define RTC_DATA_ATTR
typedef int esp_err_t;
#define ESP_OK 0
enum esp_reset_reason_t { ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_EXT, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT,
                          ESP_RST_TASK_WDT, ESP_RST_WDT, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT };
inline esp_reset_reason_t esp_reset_reason() { return ESP_RST_POWERON; }
[[noreturn]] void esp_restart();
enum esp_sleep_wakeup_cause_t { ESP_SLEEP_WAKEUP_UNDEFINED, ESP_SLEEP_WAKEUP_ALL, ESP_SLEEP_WAKEUP_EXT0, ESP_SLEEP_WAKEUP_TIMER };
extern esp_sleep_wakeup_cause_t gCausa; extern uint64_t gDormirUs; extern bool gBotonDespierta;
struct Duerme {};   // "dormirse" es saltar fuera del programa
inline esp_sleep_wakeup_cause_t esp_sleep_get_wakeup_cause() { return gCausa; }
inline int esp_sleep_disable_wakeup_source(int) { gDormirUs = 0; gBotonDespierta = false; return 0; }
inline int esp_sleep_enable_timer_wakeup(uint64_t us) { gDormirUs = us; return 0; }
typedef int gpio_num_t;
inline int esp_sleep_enable_ext0_wakeup(gpio_num_t, int) { gBotonDespierta = true; return 0; }
[[noreturn]] inline void esp_deep_sleep_start() { throw Duerme(); }
inline int gpio_hold_en(gpio_num_t) { return 0; } inline int gpio_hold_dis(gpio_num_t) { return 0; }
inline void gpio_deep_sleep_hold_en() {} inline void gpio_deep_sleep_hold_dis() {}
enum { ADC_2_5db }; inline void analogSetPinAttenuation(int, int) {}
extern float gPinMv; inline uint32_t analogReadMilliVolts(int) { return (uint32_t)gPinMv; }
inline int esp_task_wdt_status(void *) { return 1; } inline void esp_task_wdt_reset() {}
inline void esp_task_wdt_init(uint32_t, bool) {} inline void esp_task_wdt_add(void *) {}
struct TwoWire { void begin(int, int) {} }; extern TwoWire Wire;
// Particion: como la NOR de verdad, borrar pone unos y escribir solo puede poner ceros.
struct esp_partition_t { uint32_t size; }; extern esp_partition_t gPartFalsa; extern uint8_t gNor[0x22000]; extern bool gHayPart;
enum { ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, SPI_FLASH_MMAP_DATA }; typedef int spi_flash_mmap_handle_t;
inline const esp_partition_t *esp_partition_find_first(int, int, const char *n) { return gHayPart && !strcmp(n, "nodo") ? &gPartFalsa : nullptr; }
inline int esp_partition_mmap(const esp_partition_t *, uint32_t, uint32_t, int, const void **p, int *) { *p = gNor; return 0; }
inline int esp_partition_erase_range(const esp_partition_t *, uint32_t d, uint32_t n) { if (d % 4096 || n % 4096 || d + n > sizeof gNor) return 1; memset(gNor + d, 0xFF, n); return 0; }
inline int esp_partition_write(const esp_partition_t *, uint32_t d, const void *s, size_t n) { if (d + n > sizeof gNor) return 1; for (size_t i = 0; i < n; i++) gNor[d + i] &= ((const uint8_t *)s)[i]; return 0; }
