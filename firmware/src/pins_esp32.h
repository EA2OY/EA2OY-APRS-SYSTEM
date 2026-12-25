// pins_esp32.h — placas con ESP32 (2026-12-25). ESCRITO SIN TENER LAS PLACAS: compila, sin probar.
//
// Pines contrastados entre LilyGO/Heltec, Meshtastic y el firmware de CA2RXU:
//   PLACA_LORA32_V21 -> LilyGO LoRa32 V2.1_1.6 (ESP32 + SX1278). Sin boton propio.
//   PLACA_HELTEC_V3  -> Heltec WiFi LoRa 32 V3 y V3.2 (ESP32-S3 + SX1262)
//   PLACA_TBEAM      -> LilyGO T-Beam V1.0/V1.1 (AXP192) y V1.2 (AXP2101), con SX1278
// License: GPL-3.0
#pragma once

#include <Arduino.h>

#define PLACA_ESP32 1

#ifndef NO_PIN
#define NO_PIN (-1)
#endif

#undef LED_BUILTIN

#ifndef CON_IGATE
#define CON_IGATE 1   // tienen WiFi: pueden hacer de iGate (igate.h)
#endif

#if defined(PLACA_LORA32_V21) || defined(PLACA_TBEAM)
#define RADIO_SX1278 1
#define PIN_LORA_SCK 5
#define PIN_LORA_MISO 19
#define PIN_LORA_MOSI 27
#define SX127X_CS 18
#define SX127X_DIO0 26   // paquete recibido / enviado
#define SX127X_DIO1 33   // portadora detectada (escucha del canal)
#define SX127X_RESET 23
#define PIN_OLED_SDA 21
#define PIN_OLED_SCL 22
#define PIN_OLED_RST NO_PIN
#define PIN_GPS_RX 34    // el ESP32 escucha aqui (va al TX del GPS)
#define PIN_GPS_TX 12
#endif

#if defined(PLACA_LORA32_V21)
#define LED_BUILTIN 25
#define LED_ENCENDIDO HIGH
#define BUTTON_PIN 15            // la placa no trae boton: este es para ponerle uno a masa
#define WIFI_AL_ENCENDER 1       // y por eso abre su red unos minutos cada vez que se enchufa
#define PIN_BATTERY_ADC 35       // divisor 100k/100k
#define BATTERY_DIVIDER 2.0f

#elif defined(PLACA_TBEAM)
#define LED_BUILTIN 4            // enciende a nivel BAJO
#define LED_ENCENDIDO LOW
#define BUTTON_PIN 38            // el del centro (con su resistencia en la placa)
#define BOTON_DESPIERTA 1
#define PLACA_CON_PMU 1          // la bateria la lleva el AXP192 / AXP2101
#define PIN_BATTERY_ADC NO_PIN
#define BATTERY_DIVIDER 1.0f

#elif defined(PLACA_HELTEC_V3)
#define SX126X_CS 8
#define SX126X_BUSY 13
#define SX126X_DIO1 14
#define SX126X_RESET 12
#define SX126X_DIO3_TCXO_VOLTAGE 1.8
#define SX126X_RXEN RADIOLIB_NC
#define SX126X_TXEN RADIOLIB_NC
#define PIN_LORA_SCK 9
#define PIN_LORA_MISO 11
#define PIN_LORA_MOSI 10
#define PIN_OLED_SDA 17
#define PIN_OLED_SCL 18
#define PIN_OLED_RST 21
#define PIN_SENS_SDA 41          // sensores en su propio bus (Wire1)
#define PIN_SENS_SCL 42
#define PIN_VEXT 36              // a nivel BAJO da corriente a la pantalla
#define PIN_ADC_CTRL 37          // conecta el divisor. V3 a nivel bajo, V3.2 a nivel alto
#define PIN_GPS_RX 48
#define PIN_GPS_TX 47
#define LED_BUILTIN 35
#define LED_ENCENDIDO HIGH
#define BUTTON_PIN 0
#define BOTON_DESPIERTA 1
#define PIN_BATTERY_ADC 1
#define BATTERY_DIVIDER (4.9f * 1.045f)   // 390k/100k y la correccion que usa Meshtastic

#else
#error "Falta elegir la placa ESP32: PLACA_LORA32_V21, PLACA_HELTEC_V3 o PLACA_TBEAM"
#endif
