// gps.cpp de verdad (con su TinyGPS++) contra un modulo de mentira.
#include <Arduino.h>
uint32_t gReloj = 1000; static int gPulsos = 0;
static void pin(int p, int v);
struct Serie { std::string in, out; void begin(uint32_t b) { baud = b; } uint32_t baud = 0; void end() {} int available() { return (int)in.size(); }
  int read() { char c = in[0]; in.erase(0, 1); return c; } void write(const uint8_t *d, size_t n) { out.append((const char *)d, n); } void flush() {} } Serial1;
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define TWO_PI (2 * M_PI)
#define radians(x) ((x) * M_PI / 180.0)
#define degrees(x) ((x) * 180.0 / M_PI)
#define sq(x) ((x) * (x))
#define ARDUINO 100
#include <TinyGPS++.cpp>
#undef ARDUINO
#define digitalWrite pin
#include "../../../src/gps.cpp"
#undef digitalWrite
#ifdef FAKETEC_BOARD_TECHO
static const int kPin = PIN_GPS_RESET;
#else
static const int kPin = PIN_GPS_EN;
#endif
static void pin(int p, int v) { if (p == kPin && v == LOW) gPulsos++; }
int leePin(uint32_t) { return 0; } void protocolHostWrite(const char *, size_t) {}
static int mal; static void ok(const char *q, bool c) { printf("%s %s\n", c ? "ok" : "NO", q); if (!c) mal++; }
static void frase(const char *t) { uint8_t x = 0; for (const char *p = t; *p; p++) x ^= (uint8_t)*p; char b[120]; snprintf(b, sizeof b, "$%s*%02X\r\n", t, x); Serial1.in += b; }
static void pasa(int seg, const char *t) { for (int i = 0; i < seg; i++) { gReloj += 1000; if (t) frase(t); gpsUpdate(); } }
#define SIN "GNRMC,120000.00,V,,,,,,,241226,,,N"
#define CON "GNRMC,120000.00,A,4248.0000,N,00136.0000,W,0.0,0.0,241226,,,A"
static void aVel(uint32_t real, int seg) { for (int i = 0; i < seg; i++) { gReloj += 1000; if (Serial1.baud == real) frase(CON); else Serial1.in.append(70, '\x9d'); gpsUpdate(); } }
int main() {
  gpsInit(); gpsPower(true); aVel(115200, 45); ok("GPS a 115200: encuentra su velocidad en menos de 45 s", Serial1.baud == 115200 && gpsGet().fix);
  gpsPower(false); gpsPower(true); ok("y al volver a encenderlo la recuerda", Serial1.baud == 115200);
  aVel(115200, 5); gpsPower(false); gBaud = 0; gBaudBueno = false; gReloj += 20000; gpsUpdate();
  gpsInit(); gPulsos = 0; gpsPower(true);
  pasa(300, CON); ok("con posicion no se toca", gPulsos == 0 && gpsGet().fix);
  pasa(550, SIN); ok("9 min sin posicion: se espera", gPulsos == 0 && !gpsGet().fix);
#ifdef FAKETEC_BOARD_TECHO
  pasa(120, SIN); ok("a los 10 min, un reinicio", gPulsos == 1);
  pasa(1100, SIN); ok("el siguiente, a los 20", gPulsos == 1); pasa(150, SIN); ok("y ni antes ni despues", gPulsos == 2);
  pasa(36000, SIN); ok("10 h bajo techo: 9 reinicios o menos", gPulsos <= 11);
  gpsColdStart(); ok("arranque en frio en el idioma del L76K", Serial1.out == "$PCAS10,2*1E\r\n");
#else
  pasa(36000, SIN); ok("sin posicion pero hablando: no se le corta la corriente", gPulsos == 0);
  gpsColdStart(); ok("arranque en frio de u-blox", Serial1.out.size() == 12 && (uint8_t)Serial1.out[0] == 0xB5);
#endif
  pasa(20, CON); ok("vuelve la posicion", gpsGet().fix);
  int p = gPulsos; pasa(75, nullptr); ok("mudo un minuto: se reinicia", gPulsos == p + 1);
  pasa(36000, nullptr); ok("sin modulo: cada vez con mas calma", gPulsos - p < 85 && gpsReinicios() > 0);
  p = gPulsos; gpsPower(false); int q = gPulsos; pasa(36000, nullptr); ok("apagado a proposito no se toca", gPulsos == q);
  return mal;
}
