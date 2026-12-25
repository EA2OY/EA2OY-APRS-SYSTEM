// Un SX1262 de mentira, para probar radio.cpp: que hace con DIO1, el buffer y los fallos.
#pragma once
#include <Arduino.h>
#define RADIOLIB_ERR_NONE 0
#define RADIOLIB_ERR_UNKNOWN -1
#define RADIOLIB_ERR_RX_TIMEOUT -6
#define RADIOLIB_ERR_CRC_MISMATCH -7
#define RADIOLIB_CHANNEL_FREE -15
#define RADIOLIB_LORA_DETECTED -702
#define RADIOLIB_SX126X_RX_TIMEOUT_INF 0xFFFFFF
#define RADIOLIB_IRQ_RX_DEFAULT_FLAGS 0x3E2
#define RADIOLIB_IRQ_RX_DEFAULT_MASK 0x2
#define RADIOLIB_IRQ_PREAMBLE_DETECTED 2
#define RADIOLIB_SX126X_IRQ_RX_DONE 0x02
#define RADIOLIB_SX126X_IRQ_PREAMBLE_DETECTED 0x04
#define RADIOLIB_SX126X_IRQ_HEADER_VALID 0x10
#define RADIOLIB_NC 0xFFFFFFFF
#define RADIOLIB_SX126X_SYNC_WORD_PRIVATE 0x12
#define RADIOLIB_SX126X_STANDBY_RC 0
#define RADIOLIB_SX126X_CALIBRATE_ALL 0x7F
struct Chip {
  void (*isr)() = nullptr; bool dio1 = false; std::string buf; size_t len = 0;
  bool rx = false, muerto = false, ocupado = false, sinFin = false; uint32_t irq = 0; int cortes = 0; int begins = 0, txs = 0; float mhz = 0; int sf = 0;
  void sube() { dio1 = true; if (isr) isr(); }
  void llega(const char *t) { if (!rx) return; irq = 0x16; buf = t; len = buf.size(); sube(); }
  // Quitar la recepcion con un paquete a medias = perderlo.
  void corta() { if (rx && (irq & 0x14) && !(irq & 2)) cortes++; rx = false; irq = 0; }
};
extern Chip gChip;
struct SPIClass { void begin() {} void begin(int, int, int) {} }; extern SPIClass SPI;
struct Module { Module(uint32_t, uint32_t, uint32_t, uint32_t) {} };
struct SX1262 {
  explicit SX1262(Module *) {}
  int16_t begin(float f, float, uint8_t s, uint8_t, uint8_t, int8_t, uint16_t, float, bool) { gChip.begins++; if (gChip.muerto) return -2; gChip.mhz = f; gChip.sf = s; return 0; }
  void setDio1Action(void (*f)()) { gChip.isr = f; }
  int16_t setCRC(bool) { return 0; } int16_t setCurrentLimit(float) { return 0; }
  int16_t setRxBoostedGainMode(bool) { return 0; } int16_t setDio2AsRfSwitch(bool) { return 0; }
  void setRfSwitchPins(uint32_t, uint32_t) {}
  int16_t startReceive(uint32_t, uint32_t f, uint32_t, size_t) { gChip.corta(); gChip.dio1 = false; gChip.rx = (f & 4) != 0; return 0; }
  uint32_t getIrqFlags() { return gChip.irq; } int16_t clearIrqFlags(uint32_t f) { gChip.irq &= ~f; return 0; }
  int16_t startChannelScan() { if (gChip.muerto) return -2; gChip.corta(); gChip.dio1 = false; gChip.buf.clear(); if (!gChip.sinFin) gChip.sube(); return 0; }
  int16_t getChannelScanResult() { return gChip.ocupado ? RADIOLIB_LORA_DETECTED : RADIOLIB_CHANNEL_FREE; }
  int16_t transmit(const uint8_t *, size_t) { gChip.corta(); if (gChip.muerto) return -5; gChip.buf.clear(); gChip.sube(); gChip.txs++; return 0; }
  size_t getPacketLength() { return gChip.len; }
  int16_t readData(uint8_t *b, size_t n) { gChip.dio1 = false; gChip.irq = 0; memset(b, '?', n); memcpy(b, gChip.buf.data(), std::min(n, gChip.buf.size())); return 0; }
  // Como el chip: RssiPkt (-110), SnrPkt, SignalRssiPkt (-127,5). getRSSI() es el de la 7.7.1.
  uint32_t getPacketStatus() { return (220u << 16) | (0xB4u << 8) | 255u; }
  float getRSSI(bool = true) { return -127.5f; } float getSNR() { return 5; } float getFrequencyError() { return 0; }
  int16_t standby() { gChip.corta(); return 0; } int16_t standby(uint8_t, bool) { return 0; } int16_t sleep(bool) { gChip.corta(); return 0; }
  int16_t calibrate(uint8_t) { gChip.sube(); return 0; } int16_t calibrateImage(float) { return 0; }
  int16_t setFrequency(float f) { gChip.mhz = f; return 0; } int16_t setBandwidth(float) { return 0; }
  int16_t setSpreadingFactor(uint8_t s) { gChip.sf = s; return 0; } int16_t setCodingRate(uint8_t) { return 0; } int16_t setOutputPower(int8_t) { return 0; }
  int16_t writeRegister(uint16_t, uint8_t *, size_t) { return 0; }
};
// El SX1278 de las placas LilyGO: mismos avisos, pero "canal ocupado" se llama de otra manera,
// el estado del receptor se lee de un registro y no admite 18, 19 ni mas de 20 dBm.
#define RADIOLIB_PREAMBLE_DETECTED -14
#define RADIOLIB_SX127X_SYNC_WORD 0x12
#define RISING 1
extern int gDbm;
struct SX1278 : SX1262 {
  explicit SX1278(Module *m) : SX1262(m) {}
  int16_t begin(float f, float b, uint8_t s, uint8_t c, uint8_t w, int8_t p, uint16_t n, uint8_t) { if (setOutputPower(p)) return -13; gChip.rx = false; return SX1262::begin(f, b, s, c, w, p, n, 0, false); }
  void setDio0Action(void (*f)(), uint32_t) { gChip.isr = f; }
  int16_t startReceive() { gChip.corta(); gChip.dio1 = false; gChip.rx = true; return 0; }
  uint8_t getModemStatus() { return (gChip.irq & 0x10) ? 0x0B : (gChip.irq & 4) ? 0x03 : 0; }
  int16_t getChannelScanResult() { return gChip.ocupado ? RADIOLIB_PREAMBLE_DETECTED : RADIOLIB_CHANNEL_FREE; }
  float getRSSI(bool, bool) { return -110.0f; }
  int16_t setOutputPower(int8_t p) { if (p < 2 || (p > 17 && p != 20)) return -13; gDbm = p; gChip.rx = false; return 0; }
  int16_t sleep() { gChip.corta(); return 0; }
};
