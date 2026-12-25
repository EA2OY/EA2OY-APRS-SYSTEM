// radio.cpp — SX1262 physical layer (radio-blink milestone)
// RadioLib 7.7.1. Init sequence mirrors CA2RXU lora_utils.cpp + NavaTastic
// SX126xInterface (TCXO 1.8 V with XTAL fallback, DIO2 RF switch, RXEN P0.17
// on HT-RA62, boosted RX gain). License: GPL-3.0

#include "radio.h"

#include "button.h"   // buttonNoteRadioTx(): la pastilla tactil se dispara con el RF propio

#include <Arduino.h>
#include <RadioLib.h>

// Radio wiring by board (una sola fuente por placa, elegida en pins_board.h):
//   - Faketec / ProMicro   -> pins_faketec.h (SX1262 o E22P; P0.17 = RXEN o alimentacion)
//   - LilyGO T-Echo / Plus -> pins_techo.h   (SX1262; NO tiene RXEN: usa el DIO2 interno)
// El resto de este fichero no cambia: solo cambian los numeros de pin.
#include "pins_board.h"
#include "chip.h"
#include "perro.h"
#include "tnc.h"

namespace {

#ifdef RADIO_SX1278
// Las placas de LilyGO con SX1278: los mismos nombres que usa el resto del fichero.
class RadioPlaca : public SX1278 {
 public:
  explicit RadioPlaca(Module *mod) : SX1278(mod) {}
  float rssiPaquete() { return getRSSI(true, true); }
  int16_t escucha() { return startReceive(); }
};
constexpr int kPinAviso = SX127X_DIO0;   // sube con paquete recibido y con fin de escucha
// Este chip da de 2 a 17 dBm, o 20. No hay 18 ni 19.
int8_t potenciaValida(int8_t p) { return p >= 20 ? 20 : (p > 17 ? 17 : p); }
#else
constexpr int kPinAviso = SX126X_DIO1;
int8_t potenciaValida(int8_t p) { return p; }

// SX1262 subclass exposing the protected register write so the undocumented
// Heltec/Semtech RX sensitivity patch (bit 0 of 0x8B5, via Meshtastic
// #9571/#9777) can be applied and re-applied after internal calibrations.
class RadioPlaca : public SX1262 {
 public:
  explicit RadioPlaca(Module *mod) : SX1262(mod) {}
  int16_t writeReg8(uint16_t addr, uint8_t value) {
    return writeRegister(addr, &value, 1);
  }
  // Senal del ultimo paquete, la que de verdad ha llegado a la antena (RssiPkt, el PRIMER
  // byte de GetPacketStatus). El getRSSI(true) de RadioLib 7.7.1 da el TERCERO, la senal
  // estimada tras el filtro LoRa: con estaciones debiles se clavaba en -127,5 dBm cuando
  // llegaban a unos -110. Corregido por ellos en la 8.0.0 (RadioLib #1913).
  float rssiPaquete() { return -0.5f * (float)((getPacketStatus() >> 16) & 0xFFu); }
  // Recepcion continua, apuntando ademas cuando empieza un preambulo: ver radioRecibiendo().
  // DIO1 sigue avisando solo del paquete entero.
  int16_t escucha() {
    return startReceive(RADIOLIB_SX126X_RX_TIMEOUT_INF,
                        RADIOLIB_IRQ_RX_DEFAULT_FLAGS | (1UL << RADIOLIB_IRQ_PREAMBLE_DETECTED),
                        RADIOLIB_IRQ_RX_DEFAULT_MASK, 0);
  }
};
#endif

RadioPlaca *gRadio = nullptr;
int gLastErr = 0;
bool gReady = false;
bool gRxLog = false;
bool gMuted = false;
uint32_t gRxCount = 0;
uint32_t gTxCount = 0;
float gLastRssi = 0.0f;
float gLastSnr = 0.0f;
float gLastFreqErr = 0.0f;
uint32_t gCrcErrCount = 0;

volatile bool gRxFlag = false;
volatile bool gTxBusy = false;

// Un paquete que ya estaba recibido justo cuando ibamos a escuchar el canal o a
// transmitir: se lee EN ESE MOMENTO (la escucha borra el buffer de la radio) y lo
// entrega radioLoop(). Antes se perdia.
uint8_t gGuardado[255];
size_t gGuardadoLen = 0;
float gGuardadoRssi = 0.0f, gGuardadoSnr = 0.0f;

// Parametros LoRa puestos AHORA MISMO en la radio (no los de la configuracion: un
// `set` por cable no los cambia hasta reiniciar, y un cambio a prueba si).
struct Modem {
  float freqMHz = 433.775f;
  float bwKhz = 125.0f;
  uint8_t sf = 12;
  uint8_t cr = 5;
};
Modem gModem;

// Recuperacion de la radio (ver radioLoop): fallos seguidos y proximo reintento.
uint8_t gFallos = 0;
bool gApagada = false;          // radioShutdown(): apagada a proposito, no se recupera
uint32_t gReintentoMs = 0;
uint32_t gEsperaReintentoMs = 60000;
bool arrancaRadio();

RadioRxCallback gRxCb = nullptr;

uint32_t gLedUntilMs = 0;
uint32_t gLastSentMs = 0;  // last successful TX, whatever the source (OLED badge)
uint8_t gPowerDbm = 0;     // output power currently applied to the radio

constexpr uint32_t kAgcResetMs = 60000;  // Meshtastic AGC reset cadence
constexpr uint32_t kHeartbeatMs = 2000;      // Meshtastic-style heartbeat
constexpr uint32_t kCounterWrap = 10000;     // counters wrap to 0 (display/telemetry)
constexpr uint8_t kMaxPacketLen = 255;

uint32_t gLastBeatMs = 0;
uint32_t gLastAgcMs = 0;

void ISR_RAM onDio1() {
  if (!gTxBusy) gRxFlag = true;
}

void ledPulse(uint32_t ms) {
  gLedUntilMs = millis() + ms;
  digitalWrite(LED_BUILTIN, LED_ENCENDIDO);
}

void ledUpdate() {
  digitalWrite(LED_BUILTIN, (int32_t)(millis() - gLedUntilMs) < 0 ? LED_ENCENDIDO : !LED_ENCENDIDO);
}

void printRxLog(size_t len) {
  Serial.print(F("{\"radio\":\"rx\",\"len\":"));
  Serial.print(len);
  Serial.print(F(",\"rssi\":"));
  Serial.print(gLastRssi, 1);
  Serial.print(F(",\"snr\":"));
  Serial.print(gLastSnr, 1);
  Serial.println(F("}"));
}

// Saca de la radio el paquete recibido. true = hay paquete bueno en buf.
bool leePaquete(uint8_t *buf, size_t max, size_t &len) {
  len = (size_t)gRadio->getPacketLength();
  if (len > max) len = max;
  int16_t st = gRadio->readData(buf, len);
  if (st == RADIOLIB_ERR_NONE) {
    gRxCount = (gRxCount + 1) % kCounterWrap;
    gLastRssi = gRadio->rssiPaquete();
    gLastSnr = gRadio->getSNR();
    gLastFreqErr = gRadio->getFrequencyError();
    ledPulse(40);
    return true;
  }
  if (st == RADIOLIB_ERR_CRC_MISMATCH) {
    gCrcErrCount = (gCrcErrCount + 1) % kCounterWrap;
    if (gRxLog && !tncActive()) Serial.println(F("{\"radio\":\"crc\"}"));
  }
  return false;
}

// Si hay un paquete esperando, se guarda antes de que la escucha o la transmision lo
// borren. Solo cabe uno: entre dos vueltas del bucle no llega mas (SF12 tarda segundos).
void guardaPendiente() {
  if (!gRxFlag) return;
  gRxFlag = false;
  if (gGuardadoLen != 0) return;
  size_t len = 0;
  if (!leePaquete(gGuardado, sizeof(gGuardado), len)) return;
  gGuardadoLen = len;
  gGuardadoRssi = gLastRssi;
  gGuardadoSnr = gLastSnr;
}

void handleRx() {
  static uint8_t buf[kMaxPacketLen];   // fuera de la pila: solo hay 4 KB y de aqui cuelga todo
  size_t len = 0;
  if (leePaquete(buf, sizeof(buf), len)) {
    if (gRxCb) gRxCb(buf, len, gLastRssi, gLastSnr);
    // The RX log is a text line nobody asked for: it must not land in the middle
    // of a TNC/KISS session (the app would see it as garbage between frames).
    if (gRxLog && !tncActive()) printRxLog(len);
  }
}

}  // namespace

// ★ UNICO CAMINO AL AIRE (2026-09-15).
// De aqui para arriba NO hay ninguna otra llamada: todo lo que se transmite pasa
// por aprsSendTextFrame(), que es donde viven el mute, la norma del indicativo y
// el filtro de 7 bits. Aqui habia antes doTestTx(), que emitia "RADIOBLINK NNNN"
// cada 10 s por este mismo camino directo, SIN prefijo LoRa, SIN formato APRS y
// SIN indicativo: se la saltaba todo. Se elimino por decision del operador (un
// aparato que va al monte no lleva dentro una funcion capaz de emitir basura
// periodica). Si algun dia hace falta una prueba de radio, que pase por
// aprsSendTextFrame() como todo lo demas.
int16_t radioSendFrame(const uint8_t *data, size_t len) {
  if (!gReady || !gRadio) return RADIOLIB_ERR_UNKNOWN;
  // ★ T-ECHO PROJECT BUTTER (2026-09-15): se apunta la VENTANA en que el emisor esta
  //   en el aire. La pastilla capacitiva del T-Echo se dispara con el RF propio (es un
  //   fenomeno conocido de esta placa y lo dice el autor del firmware de referencia:
  //   "The transmitter interferes with the touch button"), asi que la capa del boton
  //   descarta cualquier toque cuyo flanco caiga aqui dentro: eso es un toque FANTASMA,
  //   no un dedo. El fisico no se toca: si el operador pulsa, es el.
  perroCome();   // una transmision puede tardar casi 10 s (y ~45 s si la radio falla)
  guardaPendiente();
  const uint32_t txInicioMs = millis();
  gTxBusy = true;
  int16_t st = gRadio->transmit(data, len);
  gTxBusy = false;
  buttonNoteRadioTx(txInicioMs, millis());
  gRadio->escucha();
  perroCome();
  if (st == RADIOLIB_ERR_NONE) {
    gFallos = 0;
    gTxCount = (gTxCount + 1) % kCounterWrap;
    gLastSentMs = millis();
    ledPulse(150);
  } else {
    gLastErr = st;
    if (gFallos < 255) gFallos++;
  }
  return st;
}

bool radioSetup(const DigiConfig &cfg) {
#ifdef FAKETEC_RADIO_E22P
  // E22P: power the module (HIGH at boot; LOW in future deep sleep, N-02/N-03)
  pinMode(RADIO_POWER_ENABLE_PIN, OUTPUT);
  digitalWrite(RADIO_POWER_ENABLE_PIN, HIGH);
  delay(10);
#endif

#ifdef PLACA_ESP32
  SPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI);   // el CS lo mueve RadioLib
#else
  SPI.begin();  // variant pins (P0.02/P1.15/P1.11)

#endif
  gModem.freqMHz = (float)cfg.frequencyHz / 1000000.0f;
  gModem.bwKhz = cfg.signalBandwidthKhz;
  gModem.sf = cfg.spreadingFactor;
  gModem.cr = cfg.codingRate4;
  gPowerDbm = cfg.powerDbm;
  gApagada = false;
  gReintentoMs = millis() + gEsperaReintentoMs;
  return arrancaRadio();
}

namespace {

// Arranque de la radio con los parametros de gModem/gPowerDbm. Lo usan radioSetup() y
// la recuperacion de radioLoop().
bool arrancaRadio() {
#ifdef RADIO_SX1278
  static Module module(SX127X_CS, SX127X_DIO0, SX127X_RESET, SX127X_DIO1);
#else
  static Module module(SX126X_CS, SX126X_DIO1, SX126X_RESET, SX126X_BUSY);
#endif
  static RadioPlaca radio(&module);
  gRadio = &radio;

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, !LED_ENCENDIDO);

  gReady = false;
  gRxFlag = false;
  const float freqMHz = gModem.freqMHz;
  const int8_t power = potenciaValida((int8_t)gPowerDbm);

#ifdef RADIO_SX1278
  int16_t st = radio.begin(freqMHz, gModem.bwKhz, gModem.sf, gModem.cr,
                           RADIOLIB_SX127X_SYNC_WORD, power, 8, 0);
  if (st != RADIOLIB_ERR_NONE) {
    gLastErr = st;
    return false;
  }
  radio.setDio0Action(onDio1, RISING);
  radio.setCRC(true);
  radio.setCurrentLimit(140);          // mA
#else
  // TCXO 1.8 V first; XTAL retry if the module has no TCXO (N-02 TCXO_OPTIONAL)
  int16_t st = radio.begin(freqMHz, gModem.bwKhz, gModem.sf,
                           gModem.cr, RADIOLIB_SX126X_SYNC_WORD_PRIVATE,
                           power, 8, SX126X_DIO3_TCXO_VOLTAGE, false);
  if (st != RADIOLIB_ERR_NONE) {
    st = radio.begin(freqMHz, gModem.bwKhz, gModem.sf,
                     gModem.cr, RADIOLIB_SX126X_SYNC_WORD_PRIVATE,
                     power, 8, 0.0f, false);
  }
  if (st != RADIOLIB_ERR_NONE) {
    gLastErr = st;
    return false;
  }

  radio.setDio1Action(onDio1);
  radio.setCRC(true);
  // Current limit for the PA (standard value in this ecosystem).
  // BENCH NOTE: raising it to 200 mA was tested on 2026-09-11 to see whether the
  // HT-RA62 amplifier was being starved; it made no difference, so it is back to
  // 140 mA. If a "hears but is not heard" case appears again, look at the radio
  // module / antenna first.
  radio.setCurrentLimit(140);          // mA
  radio.setRxBoostedGainMode(true);    // SX1262 RX sensitivity
  radio.setDio2AsRfSwitch(true);   // conmutacion TX/RX interna (DIO2)
  // HT-RA62: P0.17 = RXEN = enable del camino RX/LNA (RadioLib lo sube en RX y
  // lo baja en TX/idle). E22P: RADIOLIB_NC (usa su pin de alimentacion).
  radio.setRfSwitchPins(SX126X_RXEN, SX126X_TXEN);

  // Undocumented RX sensitivity patch: bit 0 of register 0x8B5 (Heltec/Semtech
  // via Meshtastic #9571/#9777). CALIBRATE_ALL clears it, so radioAgcReset()
  // re-applies it every minute.
  int16_t patchSt = radio.writeReg8(0x08B5, 0x01);
  if (!tncActive()) {
    Serial.print("radio: 0x8B5 RX patch ");
    Serial.println(patchSt == RADIOLIB_ERR_NONE ? "applied" : "FAILED");
  }
#endif

  radio.escucha();
  gFallos = 0;
  gReady = true;
  return true;
}

}  // namespace

void radioLoop() {
  uint32_t now = millis();

  // ★ LA RADIO SE RECUPERA SOLA (antes, si fallaba al arrancar, el nodo se quedaba sordo y
  //   mudo hasta que alguien lo reiniciara). Se vuelve a intentar si no arranco, o si ha
  //   fallado tres veces seguidas al escuchar/transmitir. La espera se dobla hasta 16 min.
  //   ★ EN LOS T-ECHO NO: si el arranque de la radio falla, RadioLib suelta el bus SPI, que
  //     alli lo comparte la pantalla de tinta, y volver a pedirlo la dejaria muerta.
#ifndef FAKETEC_BOARD_TECHO
  if (!gApagada && (!gReady || gFallos >= 3) && (int32_t)(now - gReintentoMs) >= 0) {
    const bool ok = arrancaRadio();
    gEsperaReintentoMs = ok ? 60000 : (gEsperaReintentoMs < 960000 ? gEsperaReintentoMs * 2
                                                                    : gEsperaReintentoMs);
    now = millis();
    gReintentoMs = now + gEsperaReintentoMs;
  }
#endif
  if (!gReady) return;

  if (gGuardadoLen != 0) {
    static uint8_t buf[kMaxPacketLen];
    const size_t len = gGuardadoLen;
    memcpy(buf, gGuardado, len);
    gGuardadoLen = 0;   // antes de entregar: al atenderlo se puede transmitir y guardar otro
    if (gRxCb) gRxCb(buf, len, gGuardadoRssi, gGuardadoSnr);
    if (gRxLog && !tncActive()) printRxLog(len);
  }

  // NOTE: here went the periodic raw TX test (doTestTx, "RADIOBLINK"). radioLoop()
  // no longer transmits anything by itself: it only services RX, the AGC reset and
  // the LED. Every frame on the air is asked for by aprsSendTextFrame().

  if (gRxFlag) {
    gRxFlag = false;
    handleRx();
  }

  // Periodic AGC reset so the 0x8B5 RX patch survives internal calibrations
  if (now - gLastAgcMs >= kAgcResetMs && !radioRecibiendo()) {
    gLastAgcMs = now;
    radioAgcReset();
  }

  // Meshtastic-style heartbeat: short blink every 2 s when nothing else lights
  if (now - gLastBeatMs >= kHeartbeatMs) {
    gLastBeatMs = now;
    if ((int32_t)(now - gLedUntilMs) >= 0) ledPulse(30);
  }

  ledUpdate();
}

bool radioReady() { return gReady; }

int radioLastErr() { return gLastErr; }

const char *radioState() {
  if (!gReady) return gLastErr ? "ERR" : "OFF";
  return gTxBusy ? "TX" : "RX";
}

const char *radioModuleName() {
#ifdef FAKETEC_RADIO_E22P
  return "E22P-433M30S";
#elif defined(RADIO_SX1278)
  return "SX1278";
#elif defined(PLACA_HELTEC_V3)
  return "SX1262";
#else
  return "HT-RA62 (SX1262)";
#endif
}

// Placa de este build. Las tres que se fabrican, y el porque en radio.h.
// OJO: el T-Echo normal y el Plus comparten electronica de bateria (LiPo 1S), asi que para
// lo que esto sirve (los umbrales de bateria) son la misma cosa.
const char *boardName() {
#if defined(FAKETEC_BOARD_TECHO)
  return "T-Echo";
#elif defined(FAKETEC_RADIO_E22P)
  return "Faketec E22P";
#elif defined(PLACA_LORA32_V21)
  return "LoRa32 V2.1";
#elif defined(PLACA_HELTEC_V3)
  return "Heltec V3";
#elif defined(PLACA_TBEAM)
  return "T-Beam";
#else
  return "Faketec HT-RA62";
#endif
}

uint32_t radioRxCount() { return gRxCount; }
uint32_t radioTxCount() { return gTxCount; }
uint32_t radioLastTxMs() { return gLastSentMs; }
float radioLastRssi() { return gLastRssi; }
float radioLastSnr() { return gLastSnr; }
float radioLastFreqErr() { return gLastFreqErr; }
uint32_t radioCrcErrCount() { return gCrcErrCount; }

void radioSetRxLog(bool on) { gRxLog = on; }
bool radioRxLog() { return gRxLog; }

void radioSetMuted(bool muted) { gMuted = muted; }
bool radioMuted() { return gMuted; }

void radioShutdown() {
  gApagada = true;
#ifdef FAKETEC_RADIO_E22P
  // E22P (N-02): first put the module to sleep over SPI (if it is up), then cut
  // its power with P0.17 LOW. The pin is forced LOW even when the radio never
  // initialised so the module can never stay powered during deep sleep.
  if (gReady && gRadio) gRadio->sleep(true);  // keepConfig (N-02)
  pinMode(RADIO_POWER_ENABLE_PIN, OUTPUT);
  digitalWrite(RADIO_POWER_ENABLE_PIN, LOW);
#elif defined(RADIO_SX1278)
  if (gReady && gRadio) gRadio->sleep();
#else
  // HT-RA62 (N-02): no power pin; the module sleeps via SPI (radio.sleep()).
  if (gReady && gRadio) gRadio->sleep(true);  // keepConfig (N-02)
#endif
  gReady = false;
  gRxFlag = false;
}

void radioApplyPower(uint8_t dbm) {
  if (!gReady || !gRadio) return;
  gPowerDbm = (uint8_t)potenciaValida((int8_t)dbm);
  gRadio->setOutputPower((int8_t)gPowerDbm);
#ifdef RADIO_SX1278
  gRadio->escucha();   // este chip deja de escuchar al cambiarla
#endif
}

uint8_t radioPowerDbm() { return gPowerDbm; }

void radioSetRxCallback(RadioRxCallback cb) { gRxCb = cb; }

bool radioApplyModem(const DigiConfig &cfg) {
  if (!gReady || !gRadio) return false;
  Modem m;
  m.freqMHz = (float)cfg.frequencyHz / 1000000.0f;
  m.bwKhz = cfg.signalBandwidthKhz;
  m.sf = cfg.spreadingFactor;
  m.cr = cfg.codingRate4;
  guardaPendiente();
  gTxBusy = true;
  gRadio->standby();
  int16_t st = gRadio->setFrequency(m.freqMHz);
  if (st == RADIOLIB_ERR_NONE) st = gRadio->setBandwidth(m.bwKhz);
  if (st == RADIOLIB_ERR_NONE) st = gRadio->setSpreadingFactor(m.sf);
  if (st == RADIOLIB_ERR_NONE) st = gRadio->setCodingRate(m.cr);
  // Aunque falle se apunta lo pedido: la recuperacion de radioLoop() arranca con esto.
  gModem = m;
  gRadio->escucha();
  gTxBusy = false;
  if (st != RADIOLIB_ERR_NONE) {
    gLastErr = st;
    gFallos = 3;
  }
  return st == RADIOLIB_ERR_NONE;
}

// Escucha del canal antes de transmitir (CAD). Dos arreglos respecto a lo que habia:
//   1) CON TOPE DE TIEMPO. RadioLib espera al pin DIO1 sin limite: si la radio no lo
//      levantaba, el nodo se quedaba colgado para siempre.
//   2) EL FIN DE LA ESCUCHA NO ES UN PAQUETE. Ese aviso llega por el mismo pin que las
//      recepciones, asi que cada escucha hacia "recibir" otra vez el ultimo paquete (se ve
//      en los registros: la misma trama repetida, con la misma senal, tras cada envio).
// ¿Esta entrando un paquete AHORA MISMO? (2026-12-24)
// Hasta el b164 no se miraba: el reinicio de la ganancia (cada 60 s) y la escucha previa a
// transmitir cortaban por la mitad lo que se estuviera recibiendo, y en SF12 un paquete dura de
// 2 a 9 s. Una marca vieja no puede dejarnos callados: el preambulo caduca a los 30 simbolos si
// no llega la cabecera, y la cabecera a los 450 (el paquete mas largo posible son unos 390).
bool radioRecibiendo() {
  static uint8_t etapa = 0;        // 0 nada, 1 preambulo, 2 cabecera
  static uint32_t desde = 0, ultima = 0;
  if (!gReady || !gRadio || gTxBusy) return false;
  const uint32_t ahora = millis();
#ifdef RADIO_SX1278
  // Estado del receptor EN ESTE INSTANTE: bit 3 cabecera buena, bit 1 enganchado a una senal.
  const uint8_t s = gRadio->getModemStatus();
  const uint8_t e = (s & 0x08) ? 2 : (s & 0x02) ? 1 : 0;
#else
  const uint32_t f = gRadio->getIrqFlags();
  const uint8_t e = (f & RADIOLIB_SX126X_IRQ_RX_DONE)             ? 0
                    : (f & RADIOLIB_SX126X_IRQ_HEADER_VALID)      ? 2
                    : (f & RADIOLIB_SX126X_IRQ_PREAMBLE_DETECTED) ? 1
                                                                  : 0;
#endif
  const uint32_t tope =
      (uint32_t)((e == 2 ? 450.0f : 30.0f) * (float)(1UL << gModem.sf) / gModem.bwKhz) + 20;
  if (e != etapa || ahora - ultima > tope) desde = ahora;
  etapa = e;
  ultima = ahora;
  if (e == 0) return false;
  if (ahora - desde <= tope) return true;
#ifdef RADIO_SX1278
  gRadio->escucha();
#else
  gRadio->clearIrqFlags(RADIOLIB_SX126X_IRQ_HEADER_VALID | RADIOLIB_SX126X_IRQ_PREAMBLE_DETECTED);
#endif
  etapa = 0;
  return false;
}

// Deja acabar el paquete que este entrando, `topeMs` como mucho. Se lee al escuchar el canal.
void radioEsperaRecepcion(uint32_t topeMs) {
  const uint32_t t0 = millis();
  while (radioRecibiendo() && millis() - t0 < topeMs) {
    perroCome();
    delay(20);
  }
}

int16_t radioScanChannel() {
  if (!gReady || !gRadio) return RADIOLIB_ERR_UNKNOWN;
  perroCome();
  if (radioRecibiendo()) return RADIOLIB_LORA_DETECTED;   // ocupado: y no se le corta
  guardaPendiente();
  gTxBusy = true;   // DIO1 durante la escucha no es una recepcion
  int16_t st = gRadio->startChannelScan();
  if (st == RADIOLIB_ERR_NONE) {
    // La escucha dura unos pocos simbolos; 32 y 50 ms de margen sobran con cualquier SF.
    const uint32_t tope = 50 + (uint32_t)(32.0f * (float)(1UL << gModem.sf) / gModem.bwKhz);
    const uint32_t t0 = millis();
    while (!digitalRead(kPinAviso) && millis() - t0 < tope) yield();
    st = digitalRead(kPinAviso) ? gRadio->getChannelScanResult()
                                  : (int16_t)RADIOLIB_ERR_RX_TIMEOUT;
#ifdef RADIO_SX1278
    if (st == RADIOLIB_PREAMBLE_DETECTED) st = RADIOLIB_LORA_DETECTED;
#endif
  }
  if (st != RADIOLIB_CHANNEL_FREE) {
    // Ocupado o fallo: se vuelve a escuchar mientras se espera el siguiente intento.
    if (st != RADIOLIB_LORA_DETECTED) {
      gLastErr = st;
      if (gFallos < 255) gFallos++;
    }
    gRadio->escucha();
  }
  gTxBusy = false;
  return st;
}

void radioRestartRx() {
  if (!gReady || !gRadio) return;
  gRadio->escucha();
}

// Periodic AGC maintenance (Meshtastic/NavaTastic resetAGC pattern): a warm
// sleep powers down the analog frontend (a plain standby->RX cycle does NOT
// reset a stuck AGC), then calibrate all blocks, re-tune image rejection,
// re-apply boosted gain + the 0x8B5 patch and resume RX.
void radioAgcReset() {
#ifndef RADIO_SX1278   // es un remedio para el SX1262
  if (!gReady || !gRadio) return;
  gTxBusy = true;  // DIO1 during the reset must not be treated as RX
  gRadio->sleep(true);
  gRadio->standby(RADIOLIB_SX126X_STANDBY_RC, true);
  gRadio->calibrate(RADIOLIB_SX126X_CALIBRATE_ALL);
  gRadio->calibrateImage(gModem.freqMHz);
  gRadio->setDio2AsRfSwitch(true);
  gRadio->setRxBoostedGainMode(true);
  gRadio->writeReg8(0x08B5, 0x01);
  gRadio->escucha();
  gTxBusy = false;
#endif
}
