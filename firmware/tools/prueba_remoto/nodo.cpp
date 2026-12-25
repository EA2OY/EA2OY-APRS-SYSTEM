// Un nodo de mentira: el codigo REAL de aprs.cpp, cli.cpp, config.cpp, store.cpp y remoto*.cpp con
// la radio, la pantalla y los sensores fingidos. Lo maneja prueba_remoto.py por la entrada
// estandar; cada orden acaba con una linea ".". La flash es un fichero: relanzarlo = reiniciar.
#include <Arduino.h>
#include <RadioLib.h>
#include <time.h>

#include "aprs.h"
#include "cli.h"
#include "config.h"
#include "diag.h"
#include "display.h"
#include "gps.h"
#include "haptic.h"
#include "igate.h"
#include "igate_red.h"
#include "power.h"
#include "radio.h"
#include "remoto.h"
#include "sensors.h"
#include "store.h"
#include "tnc.h"
#include "tracker.h"
#include "web_nodo.h"

// Lo justo de Windows, sin windows.h (choca con nombres de Arduino).
extern "C" __declspec(dllimport) void *__stdcall VirtualAlloc(void *, size_t, unsigned long, unsigned long);
extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentProcessId();
constexpr unsigned long kReservaYDa = 0x3000, kLeeYEscribe = 4;

uint32_t gReloj = 1000;
Stream Serial;
int leePin(uint32_t) { return 1; }
FNvmc gNvmc; FRng gRng; FPower gPower; FWdt gWdt;
SensorReadings gSensorCache;
Azar::operator uint32_t() const { return (uint32_t)rand(); }

#ifdef CON_PANTALLA
static const uint32_t kIni = 0x90000, kTam = 0x60000;   // con las paginas de los tracks
#else
static const uint32_t kIni = 0xC0000, kTam = 0x30000;
#endif
static const char *gFich;
static int gMv = 3900;
static bool gHexa = false, gMudoRadio = false, gOcupado = false;
static DigiConfig gC;
static double gF = 0; static int gSf = 0;

static void guardaFlash() {
  FILE *f = fopen(gFich, "wb"); fwrite((void *)(uintptr_t)kIni, 1, kTam, f); fclose(f);
}
static void sal(const char *por) { guardaFlash(); printf("%s\n.\n", por); fflush(stdout); exit(0); }

void NVIC_SystemReset() { sal("RESET"); }
void enterUf2Dfu() { sal("DFU"); }
uint32_t readResetReason() { return 4; }
void powerSleepTimed(const DigiConfig &, uint32_t s) { char b[32]; snprintf(b, 32, "DUERME %u", s); sal(b); }
bool powerUsbPresent() { return false; }
uint16_t powerReadMv() { return (uint16_t)gMv; }

bool radioReady() { return true; }
bool radioApplyModem(const DigiConfig &c) { gF = c.frequencyHz / 1e6; gSf = c.spreadingFactor; return true; }
void radioApplyPower(uint8_t) {}
void radioSetMuted(bool m) { gMudoRadio = m; }
bool radioRecibiendo() { return false; }
void radioEsperaRecepcion(uint32_t) {}
int16_t radioScanChannel() { return gOcupado ? RADIOLIB_LORA_DETECTED : RADIOLIB_CHANNEL_FREE; }
int16_t radioSendFrame(const uint8_t *d, size_t n) {
  if (gHexa) { printf("TX %.3f %d ", gF, gSf); for (size_t i = 3; i < n; i++) printf("%02x", d[i]); printf("\n"); }
  else printf("TX %.3f %d %.*s\n", gF, gSf, (int)n - 3, (const char *)d + 3);
  gReloj += 500 + (uint32_t)n * 35;   // SF12 mas o menos
  return 0;
}
void radioRestartRx() {}
uint8_t radioPowerDbm() { return gC.powerDbm; }
uint32_t radioRxCount() { return 12; }
uint32_t radioTxCount() { return 34; }
uint32_t radioCrcErrCount() { return 0; }
float radioLastRssi() { return -100; }
float radioLastSnr() { return 5; }
float radioLastFreqErr() { return 10; }

#ifndef CON_WEB
void protocolHostOut(const char *l) { printf("CABLE %s\n", l); }
void protocolHostWrite(const char *, size_t) {}
void protocolFlushSalida() {}
int usbDiagResumen(char *o, size_t n) { return snprintf(o, n, "USB"); }
int usbBombeoResumen(char *o, size_t n) { return snprintf(o, n, "USB"); }
#endif
void buttonResumen(char *o, size_t n) { snprintf(o, n, "-"); }
void diagSetActive(bool) {} bool diagActive() { return false; }
void diagSetNmea(bool) {} bool diagNmea() { return false; }
void diagRxFrame(const char *, const char *, float, float) {}
void diagTxFrame(const char *, size_t, int) {}
#ifndef CON_PANTALLA   // con ella, la pantalla es la de verdad (pantalla/pantalla.cpp)
void displayDiagTexto(char *o, size_t) { o[0] = 0; }
void displayLowBatTone() {}
void displayNoteDigi(const char *, float, float) {}
void displayNoteRx(const char *, float, float, const char *) {}
void displayNoteTx(const char *) {}
void displayPopup(const char *) {}
void displayMensaje(const char *, const char *) {}
#else
bool pantallaOrden(DigiConfig &c, const char *l);
#endif
bool hapticInit() { return false; } bool hapticEsPlus() { return false; }
bool hapticEffect(uint8_t) { return false; } void hapticAviso(HapAviso) {}
static GpsData gGps;
const GpsData &gpsGet() { return gGps; }
bool gpsEncendido();
bool gpsPowered() { return gpsEncendido(); } bool gpsColdStart() { return false; }
bool gpsSendNmea(const char *) { return false; }
const char *gpsSeenSentences() { return ""; } const char *gpsVendor() { return ""; } uint16_t gpsReinicios() { return 0; }
float sensorsBatteryVolt(const SensorReadings &) { return gMv / 1000.0f; }
static bool gWx = false; static float gT, gH, gP;   // orden "sensor T H P"
void sensorsRead(SensorReadings &r) {
  r.tempOk = r.humOk = r.pressOk = r.wxOk = gWx;
  if (!gWx) return;
  r.tempC = gT; r.hum = gH; r.pressHpa = gP; sensorsValida(r);
}
static bool gGpsOn = false;
bool gpsEncendido() { return gGpsOn; }
void sensorsI2cScan(char *o, size_t) { o[0] = 0; }
bool tncActive() { return false; } bool tncKissActive() { return false; }
bool tncKissPaused() { return false; } void tncKissPause() {} void tncKissResume() {}
void tncOutputFrame(const char *) {} uint8_t tncProtocol() { return 0; }
int16_t trackerBeaconNow(const DigiConfig &) { return 0; }

#if defined(CON_IGATE) && !defined(CON_WEB)   // la red de mentira: lo que sube se imprime, lo que baja lo pone la prueba
#include <deque>
static IgRedAjustes gAj;
static IgRedEstado gRed;
static std::deque<std::string> gBaja;
void igRedPon(const IgRedAjustes &a) {
  gAj = a;
  if (!a.on) gRed.fase = IgFase::Apagado;
  printf("RED on=%d %s %s:%u %s [%s]\n", a.on, a.red[0], a.servidor, a.puerto, a.indicativo, a.filtro);
}
IgRedEstado igRedEstado() { gRed.latidoMs = gReloj; return gRed; }
bool igRedManda(const char *t, size_t n) {
  if (gRed.fase != IgFase::Listo) return false;
  printf("IS %.*s\n", (int)n, t);
  return true;
}
bool igRedRecibe(char *o, size_t max) {
  if (gBaja.empty()) return false;
  snprintf(o, max, "%s", gBaja.front().c_str()); gBaja.pop_front();
  return true;
}
bool igRedVacia() { return true; }
bool igRedWifiEnMarcha() { return false; }
void webTexto(const DigiConfig &, char *o, size_t n, WebDi) { snprintf(o, n, "WIFI"); }
bool webPropia(const DigiConfig &, bool) { return true; }
#endif

#ifdef CON_WEB
#define main main_de_nodo
#endif
int main(int argc, char **argv) {
  gFich = argv[1];
  srand((unsigned)time(nullptr) ^ (unsigned)GetCurrentProcessId());
  if (VirtualAlloc((void *)(uintptr_t)kIni, kTam, kReservaYDa, kLeeYEscribe) !=
      (void *)(uintptr_t)kIni) { printf("SIN MEMORIA\n.\n"); return 1; }
  memset((void *)(uintptr_t)kIni, 0xFF, kTam);
  if (FILE *f = fopen(gFich, "rb")) { fread((void *)(uintptr_t)kIni, 1, kTam, f); fclose(f); }
  configSetDefaults(gC);
  storeLoad(gC);
  remotoInit();
  aprsBindConfig(&gC);
  radioApplyModem(gC);
  static char l[4096];
  while (fgets(l, sizeof l, stdin)) {
    l[strcspn(l, "\r\n")] = 0;
    if (!strncmp(l, "cable ", 6)) {
      printf("< %s\n", cliExecute(gC, l + 6, CliOrigen::Usb).c_str());
    } else if (!strncmp(l, "ble ", 4)) {
      printf("< %s\n", cliExecute(gC, l + 4, CliOrigen::Ble).c_str());
    } else if (!strncmp(l, "rx ", 3)) {
      uint8_t b[600] = {0x3C, 0xFF, 0x01};
      const size_t n = strlen(l + 3);
      memcpy(b + 3, l + 3, n);
      aprsHandleRadioPacket(b, n + 3, -90, 6);
    } else if (!strncmp(l, "pasa ", 5)) {
      const uint32_t fin = gReloj + (uint32_t)atol(l + 5);
      while ((int32_t)(fin - gReloj) > 0) {
        gReloj += 250;
        aprsMsgTick(gC, gReloj);
        aprsRespuestasTick(gC, gReloj);
        remotoTick(gC, gReloj);
#ifdef CON_IGATE
        igateTick(gC, gReloj);
#endif
      }
#ifdef CON_PANTALLA
    } else if (pantallaOrden(gC, l)) {
#endif
#if defined(CON_IGATE) && !defined(CON_WEB)
    } else if (!strncmp(l, "internet ", 9)) {
      gRed.fase = l[9] == '1' ? IgFase::Listo : IgFase::SinServidor;
      gRed.desdeMs = gReloj; strcpy(gRed.servidor, "FAKE"); strcpy(gRed.motivo, l[9] == '1' ? "" : "caido");
      igateTick(gC, gReloj);
    } else if (!strncmp(l, "is ", 3)) { gBaja.push_back(l + 3); igateTick(gC, gReloj);
    } else if (!strcmp(l, "presenta")) { if (igateTocaPresentarse(gC, gReloj)) aprsBalizaInternet(gC);
    } else if (!strcmp(l, "pantalla")) { char p[4][40] = {}; igatePantalla(p); for (auto &x : p) printf("|%s\n", x);
    } else if (!strcmp(l, "json")) {
      JsonDocument d; configToJson(gC, d.to<JsonObject>()); igateEstado(d["igate"].to<JsonObject>());
      String s; serializeJson(d, s); printf("%s\n", s.c_str());
    } else if (!strncmp(l, "pon ", 4)) {   // lo que hace {"cmd":"set"}
      JsonDocument d; deserializeJson(d, l + 4); String e;
      const bool b = configFromJson(gC, d.as<JsonObjectConst>(), e); if (b) storeSave(gC);
      printf("%d %s\n", b, e.c_str());
#endif
    } else if (!strncmp(l, "rxh ", 4)) {   // igual que rx, en hexadecimal; y lo que sale, tambien
      uint8_t b[600] = {0x3C, 0xFF, 0x01}; size_t n = 3; unsigned v;
      for (const char *p = l + 4; sscanf(p, "%2x", &v) == 1; p += 2) b[n++] = (uint8_t)v;
      gHexa = true; aprsHandleRadioPacket(b, n, -90, 6); gHexa = false;
    } else if (!strncmp(l, "sensor ", 7)) {
      char a[3][16]; gWx = sscanf(l + 7, "%15s %15s %15s", a[0], a[1], a[2]) == 3;
      if (gWx) { gT = strtof(a[0], nullptr); gH = strtof(a[1], nullptr); gP = strtof(a[2], nullptr); }
    } else if (!strncmp(l, "hora ", 5)) {   // MMDDHHMM
      unsigned m = 0, d = 0, h = 0, i = 0; gGps.timeValid = gGps.dateValid = sscanf(l + 5, "%2u%2u%2u%2u", &m, &d, &h, &i) == 4;
      gGps.utcMonth = (uint8_t)m; gGps.utcDay = (uint8_t)d; gGps.utcH = (uint8_t)h; gGps.utcM = (uint8_t)i;
    } else if (!strncmp(l, "gps ", 4)) {   // lat lon km/h rumbo; "gps 0" lo quita
      gGpsOn = gGps.fix = sscanf(l + 4, "%lf %lf %f %f", &gGps.lat, &gGps.lon, &gGps.speedKmh, &gGps.courseDeg) == 4;
    } else if (!strcmp(l, "rastro")) { printf("%d\n", aprsSendTrackerBeacon(gC, gGps, 'R'));
    } else if (!strcmp(l, "meteo")) { printf("%d\n", aprsSendWeather(gC));
    } else if (!strcmp(l, "telem")) { printf("%d\n", aprsSendTelemetry(gC));
    } else if (!strcmp(l, "oidas")) {
      HeardStation h[8]; const uint8_t n = aprsHeardStations(h, 8);
      for (uint8_t i = 0; i < n; i++) printf("%s %d %d %.4f %.4f\n", h[i].call, h[i].directa, h[i].hasPos, h[i].hasPos ? h[i].lat : 0, h[i].hasPos ? h[i].lon : 0);
    } else if (!strncmp(l, "host ", 5)) { printf("%d\n", aprsSendTextFrame(gC, l + 5, strlen(l + 5), false, true, true));   // por KISS
    } else if (!strcmp(l, "baliza")) aprsSendBeacon(gC);
    else if (!strncmp(l, "mv ", 3)) gMv = atoi(l + 3);
    else if (!strncmp(l, "ocupado ", 8)) gOcupado = l[8] == '1';
    printf(".\n");
    fflush(stdout);
  }
  guardaFlash();
  return 0;
}
