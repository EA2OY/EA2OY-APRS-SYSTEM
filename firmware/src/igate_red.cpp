// igate_red.cpp — ver igate_red.h
// License: GPL-3.0
#include "pins_board.h"
#ifdef CON_IGATE
#include "igate_red.h"
#include "igate_nucleo.h"

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>

#include <atomic>
#include <deque>
#include <mutex>
#include <string>

#ifndef IG_SEG   // las pruebas en el PC lo acortan
#define IG_SEG 1000u
#endif

namespace {

constexpr uint32_t kWifiMs = 20 * IG_SEG;       // lo que se espera a que una red conteste
constexpr uint32_t kEntrarMs = 20 * IG_SEG;     // ... y a que el servidor diga si nos admite
constexpr uint32_t kSilencioMs = 90 * IG_SEG;   // el servidor manda algo cada 20 s: esta muerto
constexpr uint32_t kEstableMs = 300 * IG_SEG;
constexpr uint32_t kEsperaMin = 5 * IG_SEG, kEsperaMax = 300 * IG_SEG;
constexpr uint32_t kRechazadoMs = 3600 * IG_SEG;
constexpr size_t kCola = 24, kLinea = 512;

std::mutex gM;   // guarda todo lo de este bloque
IgRedAjustes gPedido = {};
IgRedEstado gE = {};
std::deque<std::string> gSale, gEntra;

std::atomic<uint32_t> gVersion{0};
std::atomic<uint8_t> gMotivoWifi{0};
std::atomic<bool> gWifiOn{false}, gOcupado{false};
char gApRed[33] = "", gApClave[33] = "";   // la red propia pedida (con gM)
std::atomic<uint32_t> gApVersion{0};
std::atomic<bool> gApPedida{false}, gApLista{false}, gNoMolestes{false};
uint32_t gApVersionA = 0;

IgRedAjustes gA = {};      // los que usa la tarea
uint32_t gVersionA = 0;
WiFiClient gCli;
uint8_t gCual = 0;         // que red toca probar
uint8_t gFallosServidor = 0;
uint32_t gEspera = kEsperaMin;
uint8_t gProbar = 0;       // redes recien puestas: se prueban aunque haya alguien con la pagina

bool cambiado() { return gVersion.load() != gVersionA; }

void fase(IgFase f, const char *motivo) {
  std::lock_guard<std::mutex> l(gM);
  if (gE.fase != f) gE.desdeMs = millis();
  gE.fase = f;
  snprintf(gE.motivo, sizeof(gE.motivo), "%s", motivo);
  if (f != IgFase::Listo) {
    gE.servidor[0] = '\0';
    gSale.clear();   // una posicion de hace diez minutos no se sube como si fuera de ahora
  }
  if (f == IgFase::SinWifi || f == IgFase::Apagado) gE.red[0] = gE.ip[0] = '\0';
}

void preparaWifi() {
  static bool hecho = false;
  if (hecho) return;
  hecho = true;
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t i) {
    gMotivoWifi = i.wifi_sta_disconnected.reason;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.persistent(false);         // las claves viven en la configuracion del nodo, no por duplicado
  WiFi.setAutoReconnect(false);   // de volver a entrar se ocupa esta tarea
}

// Enciende, cambia o apaga la red propia, sin tocar la de casa.
void ponPropia() {
  if (gApVersion.load() == gApVersionA) return;
  char red[33], clave[33];
  {
    std::lock_guard<std::mutex> l(gM);
    memcpy(red, gApRed, sizeof(red));
    memcpy(clave, gApClave, sizeof(clave));
    gApVersionA = gApVersion.load();
  }
  if (!red[0]) {
    if (gApLista.exchange(false)) WiFi.softAPdisconnect(true);
    return;
  }
  preparaWifi();
  WiFi.mode(gWifiOn ? WIFI_AP_STA : WIFI_AP);
  // 4.3.2.1: ninguna casa la usa, y hay moviles que no ensenan el portal con una direccion privada.
  WiFi.softAPConfig(IPAddress(4, 3, 2, 1), IPAddress(4, 3, 2, 1), IPAddress(255, 255, 255, 0));
  gApLista = WiFi.softAP(red, clave, 1, 0, 4);
}

void late() {
  ponPropia();
  std::lock_guard<std::mutex> l(gM);
  gE.latidoMs = millis();
}

// Espera a trozos. false = han cambiado los ajustes: hay que volver a empezar.
bool espera(uint32_t ms) {
  const uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    if (cambiado()) return false;
    late();
    delay(ms < 100 ? ms : 100);
  }
  return !cambiado();
}

// Cada vez mas, hasta 5 minutos, y con algo de azar: si se cae el servidor no vuelven todos a una.
void esperaCreciente() {
  const uint32_t e = gEspera + (uint32_t)random((long)(gEspera / 4 + 1));
  gEspera = gEspera * 2 > kEsperaMax ? kEsperaMax : gEspera * 2;
  const bool habia = WiFi.status() == WL_CONNECTED;
  const uint32_t t0 = millis();
  while (millis() - t0 < e) {
    if (!espera(IG_SEG)) return;
    if (habia && WiFi.status() != WL_CONNECTED) return;   // se ha caido la WiFi: ya es otra cosa
  }
}

const char *motivoWifi(uint8_t r) {
  switch (r) {
    case WIFI_REASON_NO_AP_FOUND: return "no se ve esa red WiFi";
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT: return "clave de la WiFi mala";
    default: return "la WiFi no contesta";
  }
}

void enciendeWifi() {
  if (gWifiOn.exchange(true)) return;
  preparaWifi();
  char nombre[24];
  snprintf(nombre, sizeof(nombre), "kacho-%s", gA.indicativo);
  WiFi.setHostname(nombre);
  WiFi.mode(gApLista ? WIFI_AP_STA : WIFI_STA);
  // De todos los puntos con ese nombre, el que mejor se oiga (casas con repetidores WiFi).
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
}

void apagaWifi() {
  gCli.stop();
  if (!gWifiOn.load()) return;
  WiFi.disconnect(true);
  WiFi.mode(gApLista ? WIFI_AP : WIFI_OFF);
  gWifiOn = false;
}

bool entraEnWifi() {
  enciendeWifi();
  if (!gA.red[gCual][0]) gCual ^= 1;
  const uint8_t n = gCual;
  gMotivoWifi = 0;
  WiFi.disconnect();
  WiFi.setMinSecurity(gA.clave[n][0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN);
  WiFi.begin(gA.red[n], gA.clave[n][0] ? gA.clave[n] : nullptr);
  const uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (!espera(50)) return false;
    // El primer aviso es el de nuestro propio disconnect(): no cuenta.
    const uint8_t r = gMotivoWifi.load();
    if (r == WIFI_REASON_ASSOC_LEAVE) gMotivoWifi = 0;
    else if (r != 0 && millis() - t0 > kWifiMs / 4) break;
    if (millis() - t0 > kWifiMs) break;
  }
  if (WiFi.status() != WL_CONNECTED) {
    fase(IgFase::SinWifi, motivoWifi(gMotivoWifi.load()));
    gCual ^= 1;   // a la proxima, la otra
    return false;
  }
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  char nombre[24];
  snprintf(nombre, sizeof(nombre), "kacho-%s", gA.indicativo);
  MDNS.end();   // se le encuentra por su nombre: http://kacho-INDICATIVO.local
  if (MDNS.begin(nombre)) MDNS.addService("http", "tcp", 80);
  std::lock_guard<std::mutex> l(gM);
  snprintf(gE.red, sizeof(gE.red), "%s", gA.red[n]);
  snprintf(gE.ip, sizeof(gE.ip), "%s", WiFi.localIP().toString().c_str());
  gE.rssi = (int8_t)WiFi.RSSI();
  return true;
}

// Una linea entera del servidor. false = hay que colgar.
bool lineaDelServidor(const char *t) {
  if (t[0] == '#') {
    char serv[16] = "";
    switch (igLogin(t, serv, sizeof(serv))) {
      case IgLogin::Bueno: {
        fase(IgFase::Listo, "");
        std::lock_guard<std::mutex> l(gM);
        snprintf(gE.servidor, sizeof(gE.servidor), "%s", serv);
        gE.entradas++;
        return true;
      }
      case IgLogin::Malo: fase(IgFase::Rechazado, "el servidor no admite el passcode"); return false;
      case IgLogin::Lleno: fase(IgFase::SinServidor, "servidor lleno"); return false;
      default: return true;
    }
  }
  std::lock_guard<std::mutex> l(gM);
  if (gEntra.size() < kCola) gEntra.emplace_back(t);
  return true;
}

// Una conversacion entera con el servidor, hasta que se corta.
void sesion() {
  fase(IgFase::Entrando, "llamando al servidor");
  if (!gCli.connect(gA.servidor, gA.puerto, (int32_t)(10 * IG_SEG))) {
    fase(IgFase::SinServidor, "el servidor no contesta");
    gFallosServidor++;
    return;
  }
  char b[256];
  // Todo en un envio: hay servidores que cortan si el saludo llega a trozos.
  snprintf(b, sizeof(b), "user %s pass %s vers KachoSystem %s%s%s\r\n", gA.indicativo, gA.passcode,
           APP_BUILD_NUM, gA.filtro[0] ? " filter " : "", gA.filtro);
  gCli.write((const uint8_t *)b, strlen(b));

  static char linea[kLinea];
  size_t n = 0;
  bool larga = false, dentro = false;
  uint32_t oidoMs = millis(), rssiMs = millis();
  const uint32_t t0 = millis();
  const char *fin = "el servidor ha colgado";
  while (true) {
    if (cambiado()) { fin = "cambio de ajustes"; break; }
    late();
    int hay = gCli.available();
    if (hay > 0) {
      const int k = gCli.read((uint8_t *)b, hay < (int)sizeof(b) ? (size_t)hay : sizeof(b));
      if (k > 0) oidoMs = millis();
      for (int i = 0; i < k; i++) {
        if (b[i] == '\n') {
          while (n > 0 && linea[n - 1] == '\r') n--;
          linea[n] = '\0';
          if (n > 0 && !larga && !lineaDelServidor(linea)) {
            gCli.stop();
            return;
          }
          n = 0;
          larga = false;
        } else if (n < kLinea - 1) {
          linea[n++] = b[i];
        } else {
          larga = true;
        }
      }
      if (!dentro && igRedEstado().fase == IgFase::Listo) dentro = true;
    } else if (!gCli.connected()) {
      break;
    }
    if (WiFi.status() != WL_CONNECTED) { fin = "se ha caido la WiFi"; break; }
    if (!dentro && millis() - t0 > kEntrarMs) { fin = "el servidor no dice si nos admite"; break; }
    if (millis() - oidoMs > kSilencioMs) { fin = "el servidor se ha callado"; break; }
    if (dentro && millis() - t0 > kEstableMs) gEspera = kEsperaMin;

    std::string s;
    {
      std::lock_guard<std::mutex> l(gM);
      if (dentro && !gSale.empty()) {
        s.swap(gSale.front());
        gSale.pop_front();
        gOcupado = true;
      }
    }
    if (!s.empty()) {
      const bool ok = gCli.write((const uint8_t *)s.data(), s.size()) == s.size();
      gOcupado = false;
      if (!ok) { fin = "no se puede enviar"; break; }
    } else {
      delay(hay > 0 ? 1 : 20);   // aun con mucho trafico, el nucleo tiene que respirar
    }
    if (millis() - rssiMs > 10 * IG_SEG) {
      rssiMs = millis();
      const int8_t r = (int8_t)WiFi.RSSI();
      std::lock_guard<std::mutex> l(gM);
      gE.rssi = r;
    }
  }
  gCli.stop();
  if (dentro) gFallosServidor = 0;
  else gFallosServidor++;
  fase(WiFi.status() == WL_CONNECTED ? IgFase::SinServidor : IgFase::SinWifi, fin);
}

void vuelta() {
  late();
  if (cambiado()) {
    IgRedAjustes a;
    {
      std::lock_guard<std::mutex> l(gM);
      a = gPedido;
      gVersionA = gVersion.load();
    }
    gCli.stop();
    if ((!a.on && !a.wifi) || memcmp(a.red, gA.red, sizeof(a.red)) || memcmp(a.clave, gA.clave, sizeof(a.clave))) {
      apagaWifi();
      gCual = 0;
    }
    gA = a;
    gEspera = kEsperaMin;
    gFallosServidor = 0;
    gProbar = gA.red[1][0] ? 2 : 1;
  }
  if (!gA.on && !gA.wifi) {
    apagaWifi();
    if (igRedEstado().fase != IgFase::Apagado) fase(IgFase::Apagado, "");
    espera(500);
    return;
  }
  if (!gA.red[0][0] && !gA.red[1][0]) {
    fase(IgFase::SinWifi, "falta el nombre de la WiFi");
    espera(500);
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    if (gNoMolestes && gApLista && !gProbar) {
      espera(500);
      return;
    }
    if (gProbar) gProbar--;
    fase(IgFase::SinWifi, "buscando la WiFi");
    if (!entraEnWifi() && !cambiado()) {
      // Con dos redes puestas, la segunda se prueba enseguida.
      if (gCual == 1 && gA.red[1][0]) espera(IG_SEG);
      else esperaCreciente();
      return;
    }
    if (cambiado()) return;
  }
  gProbar = 0;
  if (!gA.on) {
    fase(IgFase::SoloWifi, "");
    gEspera = kEsperaMin;
    espera(IG_SEG);
    if (WiFi.status() != WL_CONNECTED) fase(IgFase::SinWifi, "se ha caido la WiFi");
    return;
  }
  sesion();
  if (cambiado()) return;
  if (igRedEstado().fase == IgFase::Rechazado) {
    // Insistir con una clave mala solo molesta al servidor.
    const uint32_t t0 = millis();
    while (millis() - t0 < kRechazadoMs && WiFi.status() == WL_CONNECTED)
      if (!espera(IG_SEG)) return;
    return;
  }
  if (gFallosServidor >= 6) {   // hay WiFi pero no Internet: router atascado, o probar la otra red
    gFallosServidor = 0;
    apagaWifi();
    gCual ^= 1;
  }
  esperaCreciente();
}

void tarea(void *) {
  while (true) vuelta();
}

}  // namespace

static void creaTarea() {
  static bool creada = false;
  if (!creada) creada = xTaskCreatePinnedToCore(tarea, "igate", 8192, nullptr, 1, nullptr, 0) == pdPASS;
}

void igRedPon(const IgRedAjustes &a) {
  {
    std::lock_guard<std::mutex> l(gM);
    gPedido = a;
    gE.latidoMs = millis();
    gVersion++;
  }
  if (a.on || a.wifi) creaTarea();
}

void igRedPropia(const char *red, const char *clave) {
  {
    std::lock_guard<std::mutex> l(gM);
    snprintf(gApRed, sizeof(gApRed), "%s", red);
    snprintf(gApClave, sizeof(gApClave), "%s", clave);
    gApVersion++;
  }
  gApPedida = red[0] != '\0';
  if (red[0]) creaTarea();
}

bool igRedPropiaLista() { return gApLista.load(); }
void igRedNoMolestes(bool si) { gNoMolestes = si; }

IgRedEstado igRedEstado() {
  std::lock_guard<std::mutex> l(gM);
  return gE;
}

bool igRedManda(const char *texto, size_t n) {
  std::lock_guard<std::mutex> l(gM);
  if (gE.fase != IgFase::Listo || gSale.size() >= kCola) return false;
  std::string s(texto, n);
  s += "\r\n";
  gSale.push_back(std::move(s));
  return true;
}

bool igRedRecibe(char *out, size_t max) {
  std::lock_guard<std::mutex> l(gM);
  if (gEntra.empty()) return false;
  snprintf(out, max, "%s", gEntra.front().c_str());
  gEntra.pop_front();
  return true;
}

bool igRedVacia() {
  std::lock_guard<std::mutex> l(gM);
  return gSale.empty() && !gOcupado.load();
}

bool igRedWifiEnMarcha() { return gWifiOn || gApPedida || gApLista; }

#endif  // CON_IGATE
