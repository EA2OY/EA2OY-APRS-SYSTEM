// web_nodo.cpp — ver web_nodo.h
// License: GPL-3.0
#include "web_nodo.h"
#ifdef CON_IGATE
#include <Arduino.h>
#include <esp_system.h>

#include "ax25.h"
#include "display.h"
#include "flog.h"
#include "igate_red.h"
#include "protocol.h"
#include "remoto.h"
#include "store.h"
#include "web_servidor.h"

namespace {

#ifndef WEB_MIN   // las pruebas en el PC lo acortan
#define WEB_MIN 60000u
#endif
constexpr uint32_t kMin = WEB_MIN;
constexpr uint32_t kSinUsoMs = 15 * kMin;     // la red propia se apaga si nadie la usa
constexpr uint32_t kAlEncenderMs = 5 * kMin;  // la que se abre sola en las placas sin boton
constexpr uint32_t kSinCasaMs = 5 * kMin;     // sin la WiFi de casa este rato: red propia
constexpr uint32_t kConCasaMs = 3 * kMin;     // ha vuelto la de casa
constexpr uint32_t kUsoMs = 3 * kMin;         // "hay alguien con la pagina"
constexpr uint32_t kGuardaMs = kMin / 3;         // en el arranque no se escribe en la flash
constexpr uint32_t kCambioClaveMs = 3000;     // que la pagina llegue a saber que se ha guardado

enum class Por : uint8_t { Nadie, Nuevo, SinCasa, Mano, AlEncender };

Por gPor = Por::Nadie;
uint32_t gDesdeMs = 0;        // encendida desde
uint32_t gCasaMs = 0;         // la ultima vez que estaba la de casa (o que no hacia falta)
uint32_t gSinCasaMs = 0;      // la ultima vez que NO estaba
bool gQueriaCasa = false, gVisto = false, gPorGuardar = false, gServidor = false;
char gRed[16] = "";
char gClave[33] = "";         // la que estan usando la red y la pagina
char gNodo[12] = "";
uint32_t gClaveCambiaMs = 0;
std::string gOrden;

bool pasado(uint32_t desde, uint32_t cuanto) { return millis() - desde > cuanto; }
bool alguien() { return webServUsoHace() < kUsoMs; }

// Diez letras y cifras que no se confunden al leerlas en la pantalla.
void inventaClave(DigiConfig &cfg) {
  static const char abc[] = "abcdefghjkmnpqrstuvwxyz23456789";   // 31
  char c[11];
  uint8_t n = 0, b;
  while (n < 10) {
    if (!remotoAzar(&b, 1)) return;
    if (b < 31 * 8) c[n++] = abc[b % 31];
  }
  c[10] = '\0';
  snprintf(cfg.webClave, sizeof(cfg.webClave), "%s", c);
  gPorGuardar = true;
}

void enciende(Por por) {
  const bool estaba = gPor != Por::Nadie;
  gPor = por;
  gDesdeMs = millis();
  if (estaba) return;
  uint8_t mac[6] = {};
  esp_efuse_mac_get_default(mac);
  snprintf(gRed, sizeof(gRed), "Kacho-%02X%02X", mac[4], mac[5]);
  igRedPropia(gRed, gClave);
  flogLine("EVT red propia encendida");
  displayMuestraWifi();
}

void apaga() {
  if (gPor == Por::Nadie) return;
  gPor = Por::Nadie;
  igRedPropia("", "");
  flogLine("EVT red propia apagada");
}

size_t escribe(const uint8_t *d, size_t n, uint32_t espera) { return webServEscribe(d, n, espera); }

// Encenderla sola: nodo sin estrenar, sin la WiFi de casa, o recien enchufado si no hay boton.
void decide(const DigiConfig &cfg, const IgRedEstado &e) {
  const bool quiereCasa = (cfg.wifiSsid[0] || cfg.wifiSsid2[0]) && (cfg.igateOn || cfg.webModo == 2);
  const bool casa = e.ip[0] != '\0';
  if (!quiereCasa || casa) gCasaMs = millis();
  if (!casa) gSinCasaMs = millis();
  // Quien estaba con la pagina por la WiFi de casa y la ha quitado se quedaria fuera.
  const bool sinCamino = gQueriaCasa && !quiereCasa && alguien();
  gQueriaCasa = quiereCasa;

  if (gPor == Por::Nadie) {
    if (!gVisto) {
      gVisto = true;
      if (ax25SinIndicativo(cfg.callsign)) return enciende(Por::Nuevo);
#ifdef WIFI_AL_ENCENDER
      if (esp_reset_reason() == ESP_RST_POWERON) return enciende(Por::AlEncender);
#endif
    }
    if (sinCamino) return enciende(Por::Mano);
    if (quiereCasa && pasado(gCasaMs, kSinCasaMs)) return enciende(Por::SinCasa);
    return;
  }
  if (gPor == Por::SinCasa && !quiereCasa) gSinCasaMs = gDesdeMs;
  if (gPor == Por::SinCasa && !casa && quiereCasa) return;   // sigue haciendo falta
  const uint32_t limite = gPor == Por::SinCasa      ? kConCasaMs
                          : gPor == Por::AlEncender ? kAlEncenderMs
                                                    : kSinUsoMs;
  if (webServUsoHace() > limite && pasado(gPor == Por::SinCasa ? gSinCasaMs : gDesdeMs, limite)) apaga();
}

}  // namespace

void webTick(DigiConfig &cfg, uint32_t now) {
  if (cfg.webModo == 0) {
    apaga();
    if (gServidor) {
      gServidor = false;
      webServPon(false, "", "");
      protocolSalidaBle(nullptr, false);
    }
    return;
  }
  if (now < 3000) return;   // que el arranque acabe de asentarse
  if (!cfg.webClave[0]) inventaClave(cfg);
  if (!cfg.webClave[0]) return;   // sin clave no se abre nada
  if (gPorGuardar && now > kGuardaMs && (gPor != Por::Nadie || gServidor)) {
    gPorGuardar = false;
    storeSave(cfg);
  }
  if (strcmp(cfg.webClave, gClave) != 0 || strcmp(cfg.callsign, gNodo) != 0) {
    if (!gClave[0] || (gClaveCambiaMs && pasado(gClaveCambiaMs, kCambioClaveMs))) {
      const bool otra = strcmp(cfg.webClave, gClave) != 0;
      snprintf(gClave, sizeof(gClave), "%s", cfg.webClave);
      snprintf(gNodo, sizeof(gNodo), "%s", cfg.callsign);
      gClaveCambiaMs = 0;
      if (gServidor) webServPon(true, gClave, gNodo);
      if (otra && gPor != Por::Nadie) igRedPropia(gRed, gClave);
    } else if (!gClaveCambiaMs) {
      gClaveCambiaMs = now | 1u;
    }
  } else {
    gClaveCambiaMs = 0;
  }

  const IgRedEstado e = igRedEstado();
  decide(cfg, e);
  igRedNoMolestes(gPor != Por::Nadie && alguien());
  // Antes de que haya alguna WiFi no se puede abrir la puerta: el sistema de red no esta en marcha.
  if (!gServidor && (igRedPropiaLista() || e.ip[0])) {
    gServidor = true;
    webServPon(true, gClave, gNodo);
    protocolSalidaBle(escribe, true);
  }
  if (!gServidor) return;
  webServRedPropia(igRedPropiaLista());

  // De una en una y enteras; si no cabe, a la vuelta siguiente.
  if (gOrden.empty() && webServOrden(gOrden)) gOrden += '\n';
  if (!gOrden.empty() && configProtocolEmpujaBle((const uint8_t *)gOrden.data(), gOrden.size()))
    gOrden.clear();
}

bool webPropia(const DigiConfig &cfg, bool on) {
  if (!on) {
    apaga();
    return true;
  }
  if (cfg.webModo == 0 || !gClave[0]) return false;
  enciende(Por::Mano);
  return true;
}

bool webPropiaEncendida() { return gPor != Por::Nadie; }
bool webEnUso() { return gPor != Por::Nadie || alguien(); }

void webPantalla(char lin[4][40]) {
  const IgRedEstado e = igRedEstado();
  if (gPor != Por::Nadie) {
    snprintf(lin[0], 40, "Red: %s", gRed);
    snprintf(lin[1], 40, "Clave: %s", gClave);
    snprintf(lin[2], 40, "http://4.3.2.1");
    if (strlen(gClave) > 14) {   // una larga, puesta a mano, no cabe en una linea
      snprintf(lin[1], 40, "%.18s", gClave);
      snprintf(lin[2], 40, "%s", strlen(gClave) > 18 ? gClave + 18 : "");
      snprintf(lin[3], 40, "http://4.3.2.1");
      return;
    }
    snprintf(lin[3], 40, "%s", igRedPropiaLista() ? (alguien() ? "Hay alguien dentro" : "Conecta el movil")
                                                  : "Encendiendo...");
    return;
  }
  if (e.ip[0] && gServidor) {
    snprintf(lin[0], 40, "%.22s", e.red);
    snprintf(lin[1], 40, "http://%s", e.ip);
    snprintf(lin[2], 40, "La clave, en el menu:");
    snprintf(lin[3], 40, "WIFI > Ver clave");
    return;
  }
  snprintf(lin[0], 40, "Apagado");
  snprintf(lin[1], 40, "Para configurar con");
  snprintf(lin[2], 40, "el movil, en el menu:");
  snprintf(lin[3], 40, "WIFI > Red propia");
}

void webTexto(const DigiConfig &cfg, char *out, size_t n, WebDi que) {
  const IgRedEstado e = igRedEstado();
  int k = 0;
  const auto suma = [&](const char *f, const char *a, const char *b) {
    if (k >= 0 && (size_t)k < n) k += snprintf(out + k, n - (size_t)k, f, a, b);
  };
  if (cfg.webModo == 0) suma("WIFI configurador apagado (set webModo 1)%s%s", "", "");
  else if (gPor != Por::Nadie) suma("WIFI red propia %s http://4.3.2.1%s", gRed, "");
  else suma("WIFI red propia apagada (wifi on)%s%s", "", "");
  if (e.ip[0] && que != WebDi::SoloPropia) suma(" | en casa %s http://%s", e.red, e.ip);
  if (que == WebDi::Todo && cfg.webModo && gClave[0]) suma(" | clave %s%s", gClave, "");
}

void webEstado(JsonObject o) {
  const IgRedEstado e = igRedEstado();
  const char *ip = e.ip, *red = e.red, *propia = gRed;   // ver igateEstado()
  o["propia"] = gPor != Por::Nadie;
  if (gPor != Por::Nadie) o["redPropia"] = propia;
  o["red"] = red;
  o["ip"] = ip;
  const char *motivo = e.ip[0] ? "" : e.motivo;
  o["motivo"] = motivo;
}
#endif
