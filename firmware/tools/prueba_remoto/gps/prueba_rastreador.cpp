// tracker.cpp de verdad: quien enciende y quien apaga el GPS.
#include <Arduino.h>
uint32_t gReloj = 1000; Stream Serial;
using std::max;
#ifndef TRACKER_CPP
#define TRACKER_CPP "../../../src/tracker.cpp"
#endif
#include TRACKER_CPP
static GpsData gG; static bool gOn = false, gCielo = true; static int gEnc = 0; static uint32_t gSegOn = 0;
void gpsPower(bool on) { if (on && !gOn) gEnc++; gOn = on; }
bool gpsPowered() { return gOn; }
void gpsUpdate() { if (!gOn) return; if (gCielo) { gG.fix = true; gG.lastFixMs = gReloj; } else if (gReloj - gG.lastFixMs > 10000) gG.fix = false; }
const GpsData &gpsGet() { return gG; }
bool gpsWaitFix(uint32_t) { return gG.fix; }
float gpsDistanceM(double, double, double, double) { return 0; } float gpsBearingDeg(double, double, double, double) { return 0; }
int leePin(uint32_t) { return 0; } bool powerUsbPresent() { return true; } void powerSleepTimed(const DigiConfig &, uint32_t) {}
void displayPopup(const char *) {} static int gGuardadas = 0; bool displaySaveCoords(double, double) { gGuardadas++; return true; }
static int gEnvios = 0; static int16_t gRes = 0;
int16_t aprsSendTrackerBeacon(const DigiConfig &, const GpsData &, char, const char *, bool, bool) { gEnvios++; return gRes; }
bool lastPosFill(GpsData &, bool &) { return false; } bool lastPosValid() { return false; } bool lastPosSave(const GpsData &, bool) { return true; } void gpsInit() {} bool lastPosLoad() { return false; }
static int mal; static void ok(const char *q, bool c) { printf("%s %s\n", c ? "ok" : "NO", q); if (!c) mal++; }
static DigiConfig c;
static void pasa(int seg) { gSegOn = 0; for (int i = 0; i < seg * 5; i++) { gReloj += 200; gpsManage(c, gReloj, 1800000); trackerSetCoordsTick(gReloj); if (gOn && i % 5 == 0) gSegOn++; } }
int main() {
  c.mode = 0; c.gpsInDigi = false; pasa(60); ok("repetidor sin GPS: apagado", !gOn);
  c.gpsInDigi = true; c.gpsEco = false; pasa(3600); ok("con GPS y sin ahorro: siempre encendido", gSegOn > 3590);
  c.gpsEco = true; pasa(120); pasa(3600); printf("%s %s\n", gSegOn < 900 ? "ok" : "NO", "con ahorro y quieto: encendido menos de la cuarta parte del tiempo"); if (gSegOn >= 900) mal++;
  int e = gEnc; pasa(3600); ok("y sin encenderlo y apagarlo sin parar", gEnc - e < 35);
  gCielo = false; pasa(600); pasa(3600); ok("sin cielo: busca 3 min y descansa 1", gSegOn > 2400 && gSegOn < 3000);
  c.mode = 1; pasa(5); ok("pasa a rastreador: encendido al momento", gOn); pasa(3600); ok("y no se apaga nunca", gSegOn > 3590);
  gCielo = true; pasa(5); c.mode = 0; c.gpsInDigi = false; pasa(2); ok("vuelve a repetidor sin GPS: apagado", !gOn);
  trackerSetCoordsStart(); pasa(15); ok("fijar coordenadas: a los 15 s aun no guarda", gGuardadas == 0 && gOn);
  pasa(10); ok("a los 25 s ha guardado una vez y apaga el GPS", gGuardadas == 1 && !gOn);
  auto rueda = [&](int seg) { gEnvios = 0; for (int i = 0; i < seg * 10; i++) { gReloj += 100; trackerLoop(c, gReloj); } };
  c.mode = 1; gG.fix = true; gCielo = true; gRes = -102; rueda(600); ok("en silencio: un intento por minuto, no uno por vuelta", gEnvios >= 9 && gEnvios <= 11);
  gRes = -101; rueda(120); ok("canal ocupado: otra vez a los 10 s", gEnvios >= 10 && gEnvios <= 13);
  gRes = 0; rueda(20); ok("en cuanto puede, una y basta", gEnvios == 1);
  // marcha y parada
  auto a = [&](float v, int seg) { gG.speedKmh = v; rueda(seg); return gEnvios; };
  c.trackerMinDistanceM = 0; a(0, 1000); a(50, 300); ok("semaforo de 40 s: no anuncia parada", a(0, 40) == 0); a(50, 300);
  ok("parado mas de un minuto: una baliza", a(0, 90) == 1 && gLastSpeedKmh == 0); ok("y una sola hasta los 15 min", a(0, 700) == 0);
  a(50, 300); gRes = -102; a(0, 90); gRes = 0; ok("si no pudo salir, sale despues", a(0, 70) == 1);
  return mal;
}
