// La pantalla de tinta REAL (epaper_techo.cpp entero) dibujando en el PC. Los botones entran por
// el mismo orden que en main.cpp y "foto" saca un PGM con lo que se veria.
#include <Arduino.h>
inline void analogReadResolution(int) {}
inline void analogSampleTime(int) {}
inline int analogRead(int) { return 2300; }
inline void delayMicroseconds(uint32_t) {}
#include "epaper_pc.cpp"     // lo genera prueba_remoto.py: el fichero real, sin mandar al cable

bool diagTrazaTaller() { return false; }
bool diagTrazaArranque() { return false; }
bool trackerHasLastKnown() { return false; }
int16_t trackerBeaconLastKnown(const DigiConfig &) { return 0; }
uint32_t buttonUltimoToqueConfirmado() { return 0; }
uint32_t radioLastTxMs() { return 0; }
void trackerSetCoordsStart() {}
void trackerSetCoordsCancel() {}
uint8_t trackerSetCoordsEstado() { return 0; }
uint8_t trackerSetCoordsDone() { return 0; }
uint8_t trackerSetCoordsNeed() { return 0; }
void powerSleepNow(const DigiConfig &) { printf("HA DORMIDO\n"); }
void powerShutdownNow(const DigiConfig &) { printf("SE HA APAGADO\n"); }
float gpsDistanceM(double a, double b, double c, double d) { return (float)(hypot(a - c, b - d) * 111000); }
float gpsBearingDeg(double, double, double, double) { return 0; }

static void refresca(DigiConfig &c) { displayRefresh(c, 12, 34, 5, gSensorCache); }

bool pantallaOrden(DigiConfig &c, const char *l) {
  static bool primera = true;
  if (primera) { primera = false; displayBindConfig(&c); gReady = true; gRotacion = 1; }
  if (!strcmp(l, "toca")) { if (menuIsOpen() || displayMensajeAbierto() || pantallaTracksActiva()) menuNavigate(); else displayNextScene(true); }
  else if (!strcmp(l, "corto")) { if (menuIsOpen() || displayMensajeAbierto() || pantallaTracksActiva()) menuShort(); else displayNextScene(false); }
  else if (!strcmp(l, "largo")) { if (menuIsOpen() || displayMensajeAbierto() || pantallaTracksActiva()) menuLong(); else menuOpen(); }
  else if (!strcmp(l, "doble")) { if (menuIsEditing()) menuEditCancel(); }
  else if (!strncmp(l, "msg ", 4)) { char de[12]; int n = 0; sscanf(l + 4, "%11s %n", de, &n); displayMensaje(de, l + 4 + n); }
  else if (!strncmp(l, "aviso ", 6)) displayPopup(l + 6);
  else if (!strncmp(l, "escena ", 7)) { gEscena = (uint8_t)atoi(l + 7); gDirty = true; }
  else if (!strncmp(l, "espera ", 7)) { for (int i = atoi(l + 7) * 4; i > 0; i--) { delay(250); refresca(c); } }
  else if (!strcmp(l, "estado")) printf("menu=%d cat=%d fila=%d edita=%d msg=%d tracks=%d flush=%d res=%s confirma=%d\n", menuIsOpen(), gMenuCat, gMenuIdx, menuIsEditing(), displayMensajeAbierto(), pantallaTracksActiva(), gFlushes, gResMenu, confirmacionPendiente());
  else if (!strncmp(l, "valor ", 6)) { JsonDocument d; configToJson(c, d.to<JsonObject>()); std::string s; serializeJson(d[l + 6], s); printf("%s\n", s.c_str()); }
  else if (!strncmp(l, "foto ", 5)) {
    const int g = gRotacion; gRotacion = 0; dibujaEscena(); gRotacion = g;
    FILE *f = fopen(l + 5, "wb"); fprintf(f, "P5 200 200 255\n");
    for (int i = 0; i < 40000; i++) fputc((gBuf[i / 8] >> (7 - i % 8)) & 1 ? 255 : 0, f);
    fclose(f);
  } else return false;
  return true;
}
