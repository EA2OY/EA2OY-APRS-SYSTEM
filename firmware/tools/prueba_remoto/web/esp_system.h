#pragma once
#include <random>
inline void esp_fill_random(void *b, size_t n) { static thread_local std::random_device r; for (size_t i = 0; i < n; i++) ((uint8_t *)b)[i] = (uint8_t)r(); }
inline int esp_efuse_mac_get_default(uint8_t *m) { const uint8_t k[6] = {2, 0, 0, 0, 0xAB, 0xCD}; memcpy(m, k, 6); return 0; }
enum { ESP_RST_POWERON = 1 }; inline int esp_reset_reason() { return 3; }
