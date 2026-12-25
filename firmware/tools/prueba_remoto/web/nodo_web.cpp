// Un nodo con WiFi de mentira y la pagina de verdad: protocol, usb_lector, web_nodo, web_servidor,
// igate e igate_red son los del firmware. Lo maneja prueba_web.py; tambien se puede abrir con el
// navegador en http://127.0.0.1:PUERTO (red propia) o http://127.0.1.1:PUERTO (WiFi de casa).
#include <Arduino.h>
#include "WiFi.h"
#include "../nodo.cpp"
#undef main
#include "igate/reloj_real.h"
#include "pagina_web.h"
#include "protocol.h"
#include "web_nodo.h"
WiFiFalsa WiFi;
static std::vector<uint8_t> gPag;
const uint8_t *paginaWeb(size_t &n) { n = gPag.size(); return gPag.data(); }
static ConfigProtocol gProto(gC);
static std::mutex gMo; static std::deque<std::string> gO;
static volatile bool gFin = false, gParado = false;
bool diagStreaming() { return false; } const char *radioState() { return "rx"; } int radioLastErr() { return 0; }
void tncUsbPoll() {} bool tncTnc2Active() { return false; } bool tncHandleLine(const String &) { return false; }
bool tncHandleUsbByte(uint8_t) { return false; } const char *boardName() { return "LoRa32 V2.1"; }
const char *radioModuleName() { return "SX1278"; } bool radioRxLog() { return false; } void radioSetRxLog(bool) {}
const char *sensorsWxName() { return ""; } bool displayPresent() { return true; }
void displayMuestraWifi() { printf("PANTALLA wifi\n"); fflush(stdout); }
int main(int, char **v) {
  WSADATA w; WSAStartup(0x202, &w);
  gFich = v[1];
  if (VirtualAlloc((void *)(uintptr_t)kIni, kTam, kReservaYDa, kLeeYEscribe) != (void *)(uintptr_t)kIni) return 1;
  memset((void *)(uintptr_t)kIni, 0xFF, kTam);
  if (FILE *f = fopen(gFich, "rb")) { fread((void *)(uintptr_t)kIni, 1, kTam, f); fclose(f); }
  if (FILE *f = fopen(PAGINA_WEB_FICHERO, "rb")) { uint8_t b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) gPag.insert(gPag.end(), b, b + n); fclose(f); }
  configSetDefaults(gC); storeLoad(gC); remotoInit(); aprsBindConfig(&gC); configProtocolBind(&gProto);
  std::thread([] { static char l[8192]; while (fgets(l, sizeof l, stdin)) { l[strcspn(l, "\r\n")] = 0; std::lock_guard<std::mutex> g(gMo); gO.push_back(l); } gFin = true; }).detach();
  printf("LISTO\n"); fflush(stdout);
  while (!gFin) {
    gReloj = millis();
    std::string o; { std::lock_guard<std::mutex> g(gMo); if (!gO.empty()) { o.swap(gO.front()); gO.pop_front(); } }
    if (!o.empty()) {
      if (o.compare(0, 6, "cable ") == 0) printf("< %s\n", cliExecute(gC, o.c_str() + 6, CliOrigen::Usb).c_str());
      else if (o.compare(0, 6, "radio ") == 0) printf("< %s\n", cliExecute(gC, o.c_str() + 6, CliOrigen::Rf).c_str());
      else if (o == "caida 1") { WiFi.caida = true; WiFi.estado = 0; }
      else if (o == "caida 0") WiFi.caida = false;
      else if (o == "para") gParado = true;       // la radio transmitiendo: el bucle no da vueltas
      else if (o == "sigue") gParado = false;
      else if (o == "chorro") { protocolHostOut("CHORRO"); std::string x(100, 'x'); for (int i = 0; i < 1500; i++) { char b[120]; snprintf(b, sizeof b, "%05d%s", i, x.c_str()); protocolHostOut(b); } protocolHostOut("FIN"); }
      else if (o == "pantalla") { char p[4][40] = {}; webPantalla(p); for (auto &x : p) printf("|%s\n", x); }
      else if (o == "modo") printf("modo %d uso %d\n", WiFi.modo, webEnUso());
      printf(".\n"); fflush(stdout);
    }
    if (gParado) { delay(20); continue; }
    aprsMsgTick(gC, gReloj); igateTick(gC, gReloj); webTick(gC, gReloj); gProto.atiende();
    delay(5);
  }
  guardaFlash(); fflush(stdout); _exit(0);
}
