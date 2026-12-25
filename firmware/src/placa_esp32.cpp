// placa_esp32.cpp — corriente, bateria y sueno en las placas ESP32 (2026-12-25).
// ESCRITO SIN TENER LAS PLACAS: compila, sin probar en ninguna.
//
// El ESP32 no tiene el comparador del nRF52 que despierta al subir la bateria. Aqui se
// despierta por reloj cada 15 minutos, mide ANTES de encender nada, y si no llega se vuelve
// a dormir. License: GPL-3.0
#include "pins_board.h"

#ifdef PLACA_ESP32
#include "placa_esp32.h"

#include <Wire.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

#ifdef PLACA_CON_PMU
#include <XPowersAXP192.tpp>
#include <XPowersAXP2101.tpp>
#include <XPowersLibInterface.hpp>
#endif

namespace {

constexpr uint32_t kMarcaDormido = 0x4B414348;   // la memoria RTC aguanta el sueno
constexpr uint32_t kVigiliaSegs = 900;
RTC_DATA_ATTR uint32_t gMarca = 0;
RTC_DATA_ATTR uint16_t gDespiertaMv = 0;

#ifdef PLACA_CON_PMU
XPowersLibInterface *gPmu = nullptr;

// T-Beam V1.2 = AXP2101, V1.0/V1.1 = AXP192. Los canales, como en el ejemplo de LilyGO.
void arrancaPmu() {
  gPmu = new XPowersAXP2101(Wire, PIN_OLED_SDA, PIN_OLED_SCL);
  if (!gPmu->init()) {
    delete gPmu;
    gPmu = new XPowersAXP192(Wire, PIN_OLED_SDA, PIN_OLED_SCL);
    if (!gPmu->init()) {
      delete gPmu;
      gPmu = nullptr;
    }
  }
  if (!gPmu) return;
  if (gPmu->getChipModel() == XPOWERS_AXP192) {
    gPmu->setProtectedChannel(XPOWERS_DCDC3);      // el propio ESP32: no se toca
    gPmu->disablePowerOutput(XPOWERS_DCDC2);
    gPmu->setPowerChannelVoltage(XPOWERS_DCDC1, 3300);   // pantalla
    gPmu->setPowerChannelVoltage(XPOWERS_LDO2, 3300);    // radio
    gPmu->setPowerChannelVoltage(XPOWERS_LDO3, 3300);    // GPS
    gPmu->disableIRQ(XPOWERS_AXP192_ALL_IRQ);
  } else {
    gPmu->setProtectedChannel(XPOWERS_DCDC1);      // el propio ESP32: no se toca
    const uint8_t fuera[] = {XPOWERS_DCDC2, XPOWERS_DCDC3, XPOWERS_DCDC4, XPOWERS_DCDC5,
                             XPOWERS_ALDO1, XPOWERS_ALDO4, XPOWERS_BLDO1, XPOWERS_BLDO2,
                             XPOWERS_DLDO1, XPOWERS_DLDO2, XPOWERS_CPULDO};
    for (uint8_t c : fuera) gPmu->disablePowerOutput(c);
    gPmu->setPowerChannelVoltage(XPOWERS_VBACKUP, 3300);
    gPmu->enablePowerOutput(XPOWERS_VBACKUP);
    gPmu->setPowerChannelVoltage(XPOWERS_ALDO2, 3300);   // radio
    gPmu->setPowerChannelVoltage(XPOWERS_ALDO3, 3300);   // GPS
    gPmu->setChargerConstantCurr(XPOWERS_AXP2101_CHG_CUR_500MA);
    gPmu->setChargeTargetVoltage(XPOWERS_AXP2101_CHG_VOL_4V2);
    gPmu->disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
  }
  gPmu->clearIrqStatus();
  gPmu->enableVbusVoltageMeasure();
  gPmu->enableBattVoltageMeasure();
  delay(50);   // la primera medida tarda
}

void canal(uint8_t axp192, uint8_t axp2101, bool on) {
  if (!gPmu) return;
  const uint8_t c = gPmu->getChipModel() == XPOWERS_AXP192 ? axp192 : axp2101;
  if (on) gPmu->enablePowerOutput(c);
  else gPmu->disablePowerOutput(c);
}
#endif

[[noreturn]] void duerme(uint32_t segs, bool conBoton) {
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  if (segs) esp_sleep_enable_timer_wakeup((uint64_t)segs * 1000000ULL);
#ifdef BOTON_DESPIERTA
  if (conBoton) esp_sleep_enable_ext0_wakeup((gpio_num_t)BUTTON_PIN, 0);
#else
  (void)conBoton;
#endif
#ifdef PLACA_HELTEC_V3
  // El SX1262 dormido despierta si su CS baja: se le sujeta en alto.
  pinMode(SX126X_CS, OUTPUT);
  digitalWrite(SX126X_CS, HIGH);
  gpio_hold_en((gpio_num_t)SX126X_CS);
  gpio_deep_sleep_hold_en();
#endif
  esp_deep_sleep_start();
  while (true) {}
}

}  // namespace

bool placaArranca() {
#ifdef PLACA_HELTEC_V3
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)SX126X_CS);
#endif
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
#ifdef PLACA_CON_PMU
  arrancaPmu();
#endif

  const bool dormia = gMarca == kMarcaDormido;
  if (dormia && esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER &&
      !placaConCorriente() && placaBateriaMv() < (float)gDespiertaMv)
    duerme(kVigiliaSegs, true);
  gMarca = 0;

#ifdef PLACA_CON_PMU
  canal(XPOWERS_DCDC1, XPOWERS_DCDC1, true);
  canal(XPOWERS_LDO2, XPOWERS_ALDO2, true);
#endif
#ifdef PIN_VEXT
  pinMode(PIN_VEXT, OUTPUT);
  digitalWrite(PIN_VEXT, LOW);
  delay(20);
#endif
  if (PIN_OLED_RST != NO_PIN) {
    pinMode(PIN_OLED_RST, OUTPUT);
    digitalWrite(PIN_OLED_RST, LOW);
    delay(20);
    digitalWrite(PIN_OLED_RST, HIGH);
  }
  delay(50);
  return dormia;
}

float placaBateriaMv() {
#ifdef PLACA_CON_PMU
  return gPmu && gPmu->isBatteryConnect() ? (float)gPmu->getBattVoltage() : 0.0f;
#else
#ifdef PIN_ADC_CTRL
  // V3 y V3.2 lo activan al reves: suelto, el pin esta en el nivel de reposo de SU placa.
  pinMode(PIN_ADC_CTRL, INPUT);
  delay(2);
  const int activo = !digitalRead(PIN_ADC_CTRL);
  pinMode(PIN_ADC_CTRL, OUTPUT);
  digitalWrite(PIN_ADC_CTRL, activo);
  delay(10);
  analogSetPinAttenuation(PIN_BATTERY_ADC, ADC_2_5db);
#endif
  uint32_t suma = 0;
  for (int i = 0; i < 16; i++) suma += analogReadMilliVolts(PIN_BATTERY_ADC);
#ifdef PIN_ADC_CTRL
  pinMode(PIN_ADC_CTRL, INPUT);
#endif
  return (float)suma / 16.0f * BATTERY_DIVIDER;
#endif
}

bool placaConCorriente() {
#ifdef PLACA_CON_PMU
  // Sin PMU no hay medida: mejor no dormirse que apagarse a ciegas.
  return !gPmu || gPmu->isVbusIn() || !gPmu->isBatteryConnect();
#else
  // Estas placas no saben si hay USB. Con menos de 2,5 V no hay bateria puesta (el ESP32 no
  // funcionaria con ella): va enchufada y no se duerme.
  return placaBateriaMv() < 2500.0f;
#endif
}

void placaGps(bool on) {
#ifdef PLACA_CON_PMU
  canal(XPOWERS_LDO3, XPOWERS_ALDO3, on);
#else
  (void)on;   // un GPS externo va siempre con corriente
#endif
}

void placaCallaPerifericos() {
  placaGps(false);
#ifdef PLACA_CON_PMU
  canal(XPOWERS_LDO2, XPOWERS_ALDO2, false);
#endif
#ifdef PIN_VEXT
  digitalWrite(PIN_VEXT, HIGH);
#endif
  digitalWrite(LED_BUILTIN, !LED_ENCENDIDO);
}

void placaDuermeBateria(uint16_t despiertaMv) {
  gDespiertaMv = despiertaMv;
  gMarca = kMarcaDormido;
  duerme(kVigiliaSegs, true);
}

void placaDuermeSegundos(uint32_t s) { duerme(s, false); }

void placaApaga() {
#ifdef PLACA_CON_PMU
  if (gPmu) {
    gPmu->shutdown();
    delay(1000);
  }
#endif
  duerme(0, false);
}
#endif  // PLACA_ESP32
