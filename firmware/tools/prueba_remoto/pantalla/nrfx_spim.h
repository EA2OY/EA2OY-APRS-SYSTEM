// Los registros y funciones de Nordic que nombra epaper_techo.cpp. No hacen nada: solo se
// prueba lo que se DIBUJA y lo que hacen los botones, no el cable de la pantalla.
#pragma once
#include <stdint.h>
struct FPsel { uint32_t SCK, MOSI, MISO; };
struct FDma { uint32_t PTR, MAXCNT, AMOUNT; };
struct NRF_SPIM_Type { uint32_t ENABLE, FREQUENCY, CONFIG, STALLSTAT, EVENTS_END, EVENTS_ENDTX, EVENTS_STARTED, EVENTS_STOPPED, TASKS_START, TASKS_STOP, TASKS_SUSPEND, TASKS_RESUME; FPsel PSEL; FDma TXD, RXD; };
struct NRF_GPIO_Type { uint32_t OUT, OUTSET, OUTCLR, IN, DIR, DIRSET, PIN_CNF[32]; };
struct FSaadc { uint32_t ENABLE; struct { uint32_t PSELP, PSELN; } CH[8]; };
inline NRF_SPIM_Type gSpim2; inline NRF_GPIO_Type gP0, gP1; inline FSaadc gSaadc;
#define NRF_SPIM2 (&gSpim2)
#define NRF_P0 (&gP0)
#define NRF_P1 (&gP1)
#define NRF_SAADC (&gSaadc)
enum { SAADC_CH_PSELP_PSELP_NC, SAADC_CH_PSELP_PSELP_AnalogInput7, NRF_GPIO_PIN_DIR_OUTPUT, NRF_GPIO_PIN_INPUT_CONNECT, NRF_GPIO_PIN_INPUT_DISCONNECT, NRF_GPIO_PIN_NOPULL, NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_PULLDOWN, NRF_GPIO_PIN_H0H1, NRF_GPIO_PIN_NOSENSE, NRFX_SPIM_PIN_NOT_USED, NRF_SPIM_FREQ_4M, NRF_SPIM_MODE_0, NRF_SPIM_BIT_ORDER_MSB_FIRST, NRFX_SUCCESS, SPIM_FREQUENCY_FREQUENCY_M4, SPIM_CONFIG_ORDER_MsbFirst, SPIM_CONFIG_ORDER_Pos, SPIM_CONFIG_CPOL_ActiveHigh, SPIM_CONFIG_CPOL_Pos, SPIM_CONFIG_CPHA_Leading, SPIM_CONFIG_CPHA_Pos };
struct nrfx_spim_config_t { int sck_pin, mosi_pin, miso_pin, ss_pin, frequency, mode, bit_order, irq_priority, orc; bool ss_active_high; };
struct nrfx_spim_t { int n; };
#define NRFX_SPIM_INSTANCE(n) {n}
template <class... T> int nrfx_spim_init(T...) { return NRFX_SUCCESS; }
inline void nrf_spim_enable(NRF_SPIM_Type *) {}
inline void nrf_spim_disable(NRF_SPIM_Type *) {}
template <class... T> void nrf_gpio_cfg(T...) {}
template <class... T> void nrf_gpio_cfg_input(T...) {}
template <class... T> void nrf_gpio_cfg_output(T...) {}
inline uint32_t nrf_gpio_pin_read(uint32_t) { return 1; }
inline void nrf_gpio_pin_set(uint32_t) {}
inline void nrf_gpio_pin_clear(uint32_t) {}
