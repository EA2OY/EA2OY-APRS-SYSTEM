// igate.cpp — ver igate.h
// License: GPL-3.0
#include "igate.h"
#ifdef CON_IGATE
#include <Arduino.h>
#include <RadioLib.h>
#include <string.h>

#include "aprs.h"
#include "ax25.h"
#include "chip.h"
#include "display.h"
#include "flog.h"
#include "igate_nucleo.h"
#include "igate_red.h"
#include "radio.h"

namespace {

constexpr uint32_t kRespaldoMs = 120000;     // sin Internet este rato: a repetir
constexpr uint32_t kCaducaMs = 120000;       // lo que lleve mas esperando a la radio, sobra
constexpr uint32_t kViaMs = 3600000;
constexpr uint32_t kTareaMuertaMs = 900000;

IgOidas gOidas;
IgObjetos gObjetos;
IgRitmo gRitmo;
IgCedidos gCedidos;
IgRedAjustes gPuesto = {};
bool gHayPuesto = false;
const char *gPega = "";          // por que no se puede ni intentar
int gSoloRadio = 0;
uint32_t gSinRedDesde = 0;
bool gEstabaListo = false, gPorPresentar = false;
uint32_t gPosicionMs = 0;        // ultima posicion nuestra subida (0 = ninguna)
uint32_t gSubidos = 0, gBajados = 0, gARadioN = 0, gTirados = 0;

struct Via { char call[10]; uint32_t ms; };
Via gVia[8] = {};

struct Espera { char t[250]; uint32_t ms, esperaMs; uint8_t intentos; bool mensaje; };
Espera gCola[6];
uint8_t gColaN = 0;

uint32_t vigencia(const DigiConfig &cfg) { return (uint32_t)cfg.igOidaMin * 60000u; }

bool bajaMensajes(const DigiConfig &cfg) { return cfg.igMsgRf && !cfg.txDisabled; }

void ponAjustes(const DigiConfig &cfg) {
  IgRedAjustes a;
  memset(&a, 0, sizeof(a));   // se compara entero, con los huecos incluidos
  gPega = "";
  a.on = cfg.igateOn;
  if (a.on) {
    if (!ax25ValidAddress(cfg.callsign) || ax25SinIndicativo(cfg.callsign))
      gPega = "falta el indicativo";
    else if (!cfg.wifiSsid[0] && !cfg.wifiSsid2[0]) gPega = "falta el nombre de la WiFi";
    else if (!cfg.aprsPasscode[0]) gPega = "falta el passcode";
    else if (!igPasscodeBueno(cfg.callsign, cfg.aprsPasscode))
      gPega = "el passcode no es de ese indicativo";
    if (gPega[0]) a.on = false;
  }
  a.wifi = (cfg.wifiSsid[0] || cfg.wifiSsid2[0]) &&
           (a.on || cfg.webModo == 2 || (cfg.webModo == 1 && cfg.igateOn));
  snprintf(a.red[0], sizeof(a.red[0]), "%s", cfg.wifiSsid);
  snprintf(a.red[1], sizeof(a.red[1]), "%s", cfg.wifiSsid2);
  snprintf(a.clave[0], sizeof(a.clave[0]), "%s", cfg.wifiPass);
  snprintf(a.clave[1], sizeof(a.clave[1]), "%s", cfg.wifiPass2);
  snprintf(a.servidor, sizeof(a.servidor), "%s", cfg.aprsServer);
  a.puerto = cfg.aprsPort;
  snprintf(a.filtro, sizeof(a.filtro), "%s", cfg.aprsFilter);
  snprintf(a.indicativo, sizeof(a.indicativo), "%s", cfg.callsign);
  snprintf(a.passcode, sizeof(a.passcode), "%s", cfg.aprsPasscode);
  if (gHayPuesto && memcmp(&a, &gPuesto, sizeof(a)) == 0) return;
  gPuesto = a;
  gHayPuesto = true;
  igRedPon(a);
}

void quita(uint8_t i) {
  gColaN--;
  memmove(&gCola[i], &gCola[i + 1], sizeof(gCola[0]) * (size_t)(gColaN - i));
}

// El de turno: los mensajes, delante de los objetos.
uint8_t elPrimero(bool mensaje) {
  for (uint8_t i = 0; i < gColaN; i++)
    if (gCola[i].mensaje == mensaje) return i;
  return gColaN;
}

void aLaCola(const char *t, bool mensaje, uint32_t now) {
  if (gColaN >= sizeof(gCola) / sizeof(gCola[0])) {   // llena: sobra un objeto, o el mas viejo
    const uint8_t i = elPrimero(false);
    quita(i < gColaN ? i : 0);
    gTirados++;
  }
  Espera &e = gCola[gColaN++];
  snprintf(e.t, sizeof(e.t), "%s", t);
  e.ms = now;
  // El servidor se lo ha dado a la vez a todos los iGates que oyen al destinatario: cada uno
  // espera un turno distinto, y el que oiga que otro ya lo ha bajado se calla.
  e.esperaMs = (uint32_t)random(0, 6) * 1500u;
  e.intentos = 0;
  e.mensaje = mensaje;
}

void vaciaCola(const DigiConfig &cfg, uint32_t now) {
  while (gColaN && (cfg.txDisabled || now - gCola[0].ms > kCaducaMs)) {
    gTirados++;
    quita(0);
  }
  if (!gColaN) return;
  uint8_t i = elPrimero(true);
  const bool mensaje = i < gColaN;
  if (!mensaje) i = 0;
  // Si esta entrando algo, primero se escucha: puede ser justo ese mensaje.
  if (now - gCola[i].ms < gCola[i].esperaMs || radioRecibiendo()) return;
  if (!gRitmo.permite(now, mensaje ? 0 : 3)) return;
  const int16_t st = aprsSendTextFrame(cfg, gCola[i].t, strlen(gCola[i].t));
  if (st != RADIOLIB_ERR_NONE && ++gCola[i].intentos < 3) return;
  if (st == RADIOLIB_ERR_NONE) {
    gARadioN++;
    displayNoteTx("IS>RF");
    flogLine("TX IG %s", strchr(gCola[i].t, '}'));
  } else {
    gTirados++;
  }
  quita(i);
}

void deInternet(DigiConfig &cfg, char *linea, uint32_t now) {
  igSinAcentos(linea);
  IgLinea l;
  if (!igLee(linea, l)) return;
  if (l.deInternet) gOidas.enInternet(l.de, now);
  char para[10], frame[250];
  const char *texto;
  if (igMensaje(l.info, para, &texto)) {
    switch (aprsMensajeDeInternet(cfg, l.de, l.info)) {
      case AprsInternet::Atendido: gBajados++; return;
      case AprsInternet::Descartado: return;
      case AprsInternet::DeOtro: break;
    }
    if (!bajaMensajes(cfg) || l.vedada || igEsDefinicion(texto)) return;
    const int8_t oida = gOidas.oida(para, now, vigencia(cfg));
    if (oida == 0 || gOidas.estaEnInternet(para, now)) return;
    // Si se la oye directamente no hace falta que nadie lo repita: medio aire.
    char ruta[48];
    aprsRuta(cfg, ruta, sizeof(ruta));
    if (igARadio(l, cfg.callsign, DigiConfig::kKachoSystemTocall, oida == 2 ? "" : ruta, frame,
                 sizeof(frame)))
      aLaCola(frame, true, now);
    else gTirados++;
    return;
  }
  if ((l.info[0] == ';' || l.info[0] == ')') && cfg.igObjRf && !cfg.txDisabled && !l.vedada &&
      gColaN < 3 && gObjetos.toca(l.info, now)) {
    char ruta[48];
    aprsRuta(cfg, ruta, sizeof(ruta));
    if (igARadio(l, cfg.callsign, DigiConfig::kKachoSystemTocall, ruta, frame, sizeof(frame)))
      aLaCola(frame, false, now);
  }
}

const char *textoFase(IgFase f) {
  switch (f) {
    case IgFase::Apagado: return "apagado";
    case IgFase::SinWifi: return "sin WiFi";
    case IgFase::SinServidor: return "sin servidor";
    case IgFase::Entrando: return "entrando";
    case IgFase::Listo: return "listo";
    case IgFase::SoloWifi: return "solo WiFi";
    default: return "rechazado";
  }
}

}  // namespace

bool igateListo() {
  // Se pregunta mucho por vuelta: con la fase basta, y se cierra enseguida.
  return gHayPuesto && gPuesto.on && igRedEstado().fase == IgFase::Listo;
}

void igateTick(DigiConfig &cfg, uint32_t now) {
  ponAjustes(cfg);
  if (!gPuesto.on) {
    gEstabaListo = false;
    if (!cfg.igateOn) gSinRedDesde = now;
    gColaN = 0;
    return;
  }
  const IgRedEstado e = igRedEstado();
  const bool listo = e.fase == IgFase::Listo;
  if (listo != gEstabaListo) {
    gEstabaListo = listo;
    gSinRedDesde = now;
    if (listo) {
      gPorPresentar = true;
      flogLine("EVT igate listo %s %s", e.red, e.servidor);
    } else {
      flogLine("EVT igate sin red: %s", e.motivo);
    }
    displayPopup(listo ? "iGate conectado" : "iGate sin Internet");
  }
  // La tarea de la red colgada: el vigilante del chip no la ve, porque el bucle sigue vivo.
  if (millis() - e.latidoMs > kTareaMuertaMs && (int32_t)(millis() - e.latidoMs) > 0) {
    flogLine("EVT igate: la red no responde, reinicio");
    NVIC_SystemReset();
  }
  char linea[512];
  for (int i = 0; i < 4 && igRedRecibe(linea, sizeof(linea)); i++) deInternet(cfg, linea, now);
  vaciaCola(cfg, now);
}

bool igateDigiDeRespaldo(const DigiConfig &cfg) {
  return cfg.igateOn && cfg.igRespaldo && !igateListo() && millis() - gSinRedDesde > kRespaldoMs;
}

void igateOida(const char *call, const char *trama) {
  const char *dp = strchr(trama, ':'), *ast = strchr(trama, '*');
  gOidas.apunta(call, !(ast && dp && ast < dp), millis());
}

void igateOyeOtroIgate(const char *call, const char *info) {
  IgLinea l;
  if (!igLee(info + 1, l) || !l.deInternet) return;
  const uint32_t now = millis();
  gOidas.enInternet(call, now);   // si baja cosas de Internet, es que esta conectado
  gOidas.enInternet(l.de, now);
  for (uint8_t i = 0; i < gColaN; i++) {
    IgLinea m;
    if (!gCola[i].mensaje || !igLee(strchr(gCola[i].t, '}') + 1, m)) continue;
    if (strcasecmp(m.de, l.de) != 0 || strcmp(m.info, l.info) != 0) continue;
    if (gCedidos.cede(l.de, l.info, now)) quita(i);
    return;
  }
}

void igateSube(const DigiConfig &cfg, const char *trama, size_t n, float rssi, float snr) {
  if (!igateListo()) return;
  char b[512];
  size_t k = 0;
  if (cfg.igMeta) {
    k = igMeta(rssi, snr, cfg.spreadingFactor, cfg.signalBandwidthKhz, cfg.codingRate4,
               cfg.frequencyHz, b, 160);
    if (k) k += (size_t)snprintf(b + k, sizeof(b) - k, "\r\n");
  }
  const size_t m = igSube(trama, n, cfg.callsign, bajaMensajes(cfg), b + k, sizeof(b) - k);
  if (m && igRedManda(b, k + m)) gSubidos++;
}

IgSoloRadio::IgSoloRadio() { gSoloRadio++; }
IgSoloRadio::~IgSoloRadio() { gSoloRadio--; }

IgSalida igateSalida(const DigiConfig &cfg, const char *trama, size_t n) {
  if (gSoloRadio || !igateListo() || !aprsEsNuestra(cfg, trama)) return IgSalida::No;
  char b[300];
  const size_t m = igPropia(trama, n, b, sizeof(b));
  if (!m || !igRedManda(b, m)) return IgSalida::No;
  gSubidos++;
  const char *info = strchr(b, ':') + 1;
  const bool posicion = strchr("!=/@", *info) != nullptr;
  if (posicion) gPosicionMs = millis() | 1u;
  // Los mensajes y los objetos van siempre por los dos sitios: su destinatario puede estar en
  // la radio. Las definiciones de telemetria son mensajes, pero a nosotros mismos.
  const bool automatica = posicion || strchr(">T_", *info) != nullptr ||
                          (*info == ':' && strlen(info) > 11 && igEsDefinicion(info + 11));
  return cfg.igSoloInternet && automatica ? IgSalida::SoloInternet : IgSalida::Subida;
}

bool igateMandaMensaje(const char *desde, const char *tocall, const char *para, const char *texto) {
  char b[200];
  const int n = snprintf(b, sizeof(b), "%s>%s,TCPIP*::%-9.9s:%s", desde, tocall, para, texto);
  if (n <= 0 || (size_t)n >= sizeof(b) || !igateListo()) return false;
  if (!igRedManda(b, (size_t)n)) return false;
  gSubidos++;
  return true;
}

void igateAnotaVia(const char *call, bool internet) {
  Via *sitio = &gVia[0];
  for (Via &v : gVia) {
    if (strcasecmp(v.call, call) == 0) {
      if (internet) v.ms = millis();
      else v.call[0] = '\0';
      return;
    }
    if (!v.call[0] || (sitio->call[0] && millis() - v.ms > millis() - sitio->ms)) sitio = &v;
  }
  if (!internet) return;
  snprintf(sitio->call, sizeof(sitio->call), "%s", call);
  sitio->ms = millis();
}

bool igatePorInternet(const char *call) {
  if (!igateListo()) return false;
  for (const Via &v : gVia)
    if (v.call[0] && strcasecmp(v.call, call) == 0) return millis() - v.ms < kViaMs;
  return false;
}

bool igateTocaPresentarse(const DigiConfig &cfg, uint32_t now) {
  if (!gPorPresentar || !gEstabaListo || now < 10000) return false;
  gPorPresentar = false;
  return gPosicionMs == 0 || now - gPosicionMs >= (uint32_t)cfg.beaconIntervalMin * 60000u;
}

void igateEsperaEnvios(uint32_t ms) {
  const uint32_t t0 = millis();
  while (igateListo() && !igRedVacia() && millis() - t0 < ms) delay(20);
  if (igateListo()) delay(200);   // que el chip termine de sacarlo
}

bool igateHora(struct tm *utc) {
  const time_t t = time(nullptr);
  return t > 1700000000 && gmtime_r(&t, utc) != nullptr;
}

const char *igateFase() {
  if (gPega[0]) return gPega;
  return textoFase(gPuesto.on ? igRedEstado().fase : IgFase::Apagado);
}

void igateTexto(char *out, size_t n) {
  const IgRedEstado e = igRedEstado();
  const uint32_t min = (millis() - e.desdeMs) / 60000u;
  if (igateListo())
    snprintf(out, n, "IGATE %s %lumin subidos %lu, a radio %lu, oidas %u", e.servidor,
             (unsigned long)min, (unsigned long)gSubidos, (unsigned long)gARadioN,
             (unsigned)gOidas.cuantas(millis(), 3600000u));
  else
    snprintf(out, n, "IGATE %s%s%s", igateFase(), !gPega[0] && e.motivo[0] ? ": " : "",
             gPega[0] ? "" : e.motivo);
}

void igateEstado(JsonObject o) {
  const IgRedEstado e = igRedEstado();
  // Con const char * ArduinoJson copia el texto; con la matriz tal cual se quedaria apuntando a
  // `e`, que deja de existir al salir de aqui.
  const char *red = e.red, *ip = e.ip, *servidor = e.servidor;
  o["on"] = gPuesto.on;
  o["listo"] = igateListo();
  o["fase"] = igateFase();
  o["motivo"] = gPega[0] ? gPega : e.motivo;
  o["red"] = red;
  o["ip"] = ip;
  o["rssi"] = e.rssi;
  o["servidor"] = servidor;
  o["segs"] = (millis() - e.desdeMs) / 1000u;
  o["entradas"] = e.entradas;
  o["subidos"] = gSubidos;
  o["paraMi"] = gBajados;
  o["aRadio"] = gARadioN;
  o["tirados"] = gTirados;
  o["oidas"] = gOidas.cuantas(millis(), 3600000u);
}

void igatePantalla(char lin[4][40]) {
  const IgRedEstado e = igRedEstado();
  if (igateListo()) {
    snprintf(lin[0], 40, "Listo  %s", e.servidor);
    snprintf(lin[1], 40, "%.14s  %ddBm", e.red, e.rssi);
    snprintf(lin[2], 40, "Sube %lu  A radio %lu", (unsigned long)gSubidos, (unsigned long)gARadioN);
    snprintf(lin[3], 40, "Oye %u  %s", (unsigned)gOidas.cuantas(millis(), 3600000u), e.ip);
    return;
  }
  snprintf(lin[0], 40, "%s", gPega[0] ? "Parado:" : igateFase());
  // El motivo, partido por palabras: en la linea caben unas 22 letras.
  const char *p = gPega[0] ? gPega : e.motivo;
  for (int i = 1; i < 4 && *p; i++) {
    size_t n = strlen(p);
    if (n > 22) {
      n = 22;
      while (n > 8 && p[n] != ' ') n--;
    }
    snprintf(lin[i], 40, "%.*s", (int)n, p);
    p += n;
    while (*p == ' ') p++;
  }
}
#endif  // CON_IGATE
