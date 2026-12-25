// remoto.cpp — ver remoto.h. License: GPL-3.0

#include "remoto.h"
#include "nvm.h"

#include <RadioLib.h>
#include "chip.h"
#ifdef PLACA_ESP32
#include <bootloader_random.h>
#include "igate_red.h"
#endif
#include <string.h>
#ifndef BLE_FUERA
#include "nrf_soc.h"   // azar del SoftDevice
#endif

#include "aprs.h"
#include "ax25.h"
#include "cli.h"
#include "display.h"
#include "flog.h"
#include "power.h"
#include "radio.h"
#include "store.h"

namespace {

// ---------------------------------------------------------------------------
//  La flash: dos paginas de 4 KB. Cada guardado AÑADE un registro (unos 21 por pagina) y
//  solo al llenarse se borra la otra pagina y se sigue alli. Asi una orden gasta 1/21 de
//  borrado, y un corte de luz a mitad de la escritura deja valido el registro anterior.
// ---------------------------------------------------------------------------
constexpr uint32_t kPag[2] = {0xE5000, 0xE6000};
constexpr uint32_t kPagTam = 0x1000;
constexpr uint32_t kMagic = 0x544D4552;   // "REMT"

struct Estado {
  uint32_t magic;
  uint32_t seq;
  uint32_t hayClave;
  uint8_t clave[kRemClave];
  uint32_t miNum;                  // el ultimo numero que HE FIRMADO yo
  RemEmisor emisores[kRemEmisores];   // el ultimo que he ACEPTADO de cada uno
  uint32_t crc;
};
static_assert(sizeof(Estado) % 4 == 0, "la flash se escribe por palabras");
constexpr size_t kPorPag = kPagTam / sizeof(Estado);

Estado gE;
size_t gHueco = 0;   // siguiente hueco (0 .. 2*kPorPag-1)

uint32_t crc32(const uint8_t *d, size_t n) {
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = (c >> 1) ^ (0xEDB88320u & (uint32_t)-(int32_t)(c & 1u));
  }
  return ~c;
}
uint32_t crcDe(const Estado &e) { return crc32((const uint8_t *)&e, offsetof(Estado, crc)); }

uint32_t dirDe(size_t hueco) {
  return kPag[hueco / kPorPag] + (uint32_t)(hueco % kPorPag) * sizeof(Estado);
}

void flashLee(uint32_t dir, void *out, size_t n) { memcpy(out, nvmPtr(dir), n); }

bool huecoLibre(size_t h) {
  Estado e;
  flashLee(dirDe(h), &e, sizeof(e));
  const uint8_t *p = (const uint8_t *)&e;
  for (size_t i = 0; i < sizeof(e); i++)
    if (p[i] != 0xFF) return false;
  return true;
}

bool guarda() {
  // Misma regla que la configuracion: con la bateria en las ultimas no se escribe.
  if (!powerUsbPresent() && powerReadMv() < 3000) return false;
  gE.magic = kMagic;
  gE.seq++;
  gE.crc = crcDe(gE);
  // Dentro de la pagina se salta lo que no este en blanco (un registro a medias).
  while (gHueco % kPorPag != 0 && !huecoLibre(gHueco)) gHueco = (gHueco + 1) % (2 * kPorPag);
  // Al empezar pagina se borra. El registro bueno esta en la OTRA: nunca se borra el ultimo.
  if (gHueco % kPorPag == 0 && !nvmBorra(dirDe(gHueco))) return false;
  if (!nvmEscribe(dirDe(gHueco), (const uint32_t *)&gE, sizeof(gE) / 4)) return false;
  Estado v;
  flashLee(dirDe(gHueco), &v, sizeof(v));
  gHueco = (gHueco + 1) % (2 * kPorPag);
  return memcmp(&v, &gE, sizeof(v)) == 0;
}

// ---------------------------------------------------------------------------
//  Cambio a prueba
// ---------------------------------------------------------------------------
constexpr uint32_t kPruebaMs = 10UL * 60UL * 1000UL;
constexpr size_t kMaxAjustes = 6;

struct Prueba {
  bool activa = false;     // hay un cambio pedido
  bool aplicada = false;   // y ya esta puesto (antes se contesta con lo viejo)
  uint8_t n = 0;
  char clave[kMaxAjustes][24];
  char valor[kMaxAjustes][kRemTextoMax + 1];
  char de[12];
  uint32_t desdeMs = 0;
  DigiConfig antes, nueva;
};
Prueba gP;

enum class Aplazada : uint8_t { Nada, Reinicia, Duerme, AplicaPrueba, DeshazPrueba };
Aplazada gAplazada = Aplazada::Nada;
uint32_t gAplazadaMs = 0;
uint32_t gDuermeSegs = 0;

// Orden recibida que espera su turno (ver remotoEntra). Si llega otra antes de atenderla se
// pierde la segunda: quien la manda la repite solo al minuto.
bool gHayEntrante = false;
char gEntranteDe[12];
RemOrden gEntrante;

// Ultima orden atendida: si llega repetida (no oyeron la respuesta) se contesta lo mismo sin
// volver a ejecutarla.
char gUltDe[12] = "";
uint32_t gUltNum = 0;
String gUltTexto;

void copia(char *out, size_t max, const char *in) {
  strncpy(out, in, max - 1);
  out[max - 1] = '\0';
}

bool aplaza(Aplazada a) {
  if (gAplazada != Aplazada::Nada) return false;
  gAplazada = a;
  gAplazadaMs = millis();
  return true;
}

String valorDe(const DigiConfig &cfg, const char *clave) {
  JsonDocument d;
  configToJson(cfg, d.to<JsonObject>());
  JsonVariantConst v = d[clave];
  if (v.isNull()) return String();
  String s;
  if (v.is<const char *>()) s = v.as<const char *>();
  else serializeJson(v, s);
  return s;
}

bool pruebaTiene(const char *a, const char *b = nullptr, const char *c = nullptr,
                 const char *d = nullptr) {
  for (uint8_t i = 0; i < gP.n; i++)
    for (const char *k : {a, b, c, d})
      if (k != nullptr && strcmp(gP.clave[i], k) == 0) return true;
  return false;
}
bool pruebaTocaRadio() {
  return pruebaTiene("frequency", "spreadingFactor", "signalBandwidth", "codingRate4");
}

void ponEnMarcha(const DigiConfig &cfg) {
  radioSetMuted(cfg.txDisabled);
  if (pruebaTocaRadio()) radioApplyModem(cfg);
  radioApplyPower(cfg.powerDbm);
}

// Donde esta ahora el nodo: indicativo y frecuencia, que es lo que hay que saber para el ok.
String dondeEstoy(const DigiConfig &cfg) {
  String s = cfg.callsign;
  s += " en ";
  s += String((double)cfg.frequencyHz / 1000000.0, 3);
  s += " SF";
  s += String((int)cfg.spreadingFactor);
  return s;
}

// Deja lo que esta a prueba como estaba. Solo esas claves: lo demas que se haya cambiado
// durante la prueba (un mute, algo del menu) se respeta.
void deshaz(DigiConfig &cfg) {
  if (!gP.activa) return;
  if (gP.aplicada) {
    JsonDocument todo, cambio;
    configToJson(cfg, todo.to<JsonObject>());
    remotoAntesDeGuardar(todo.as<JsonObject>());
    for (uint8_t i = 0; i < gP.n; i++)
      cambio[(const char *)gP.clave[i]] = todo[(const char *)gP.clave[i]];
    String err;
    if (!configFromJson(cfg, cambio.as<JsonObjectConst>(), err)) cfg = gP.antes;
    ponEnMarcha(cfg);
  }
  gP.activa = gP.aplicada = false;
}

String ordenSet(DigiConfig &cfg, const char *de, String resto) {
  if (gP.activa) return "ERR ya hay un cambio a prueba: ok o cancela";
  resto.trim();
  Prueba &p = gP;
  p.n = 0;
  bool aPrueba = false;
  static DigiConfig nueva;   // casi 1 KB: fuera de la pila
  nueva = cfg;
  String hecho;
  while (resto.length() > 0) {
    if (p.n >= kMaxAjustes) return "ERR demasiados ajustes";
    const int sp = resto.indexOf(' ');
    if (sp <= 0 || sp >= (int)sizeof(p.clave[0])) return "ERR set <clave> <valor>";
    const String k = resto.substring(0, sp);
    resto = resto.substring(sp + 1);
    resto.trim();
    String v = resto;
    if (remAjusteDeTexto(k.c_str())) {
      resto = "";                          // el valor es todo lo que queda, con sus espacios
    } else {
      const int f = resto.indexOf(' ');
      v = (f < 0) ? resto : resto.substring(0, f);
      resto = (f < 0) ? String("") : resto.substring(f + 1);
      resto.trim();
    }
    const RemClave c = remClaseDeAjuste(k.c_str());
    if (c == RemClave::No) return "ERR " + k + " no se cambia por radio";
    if (v.length() == 0) return "ERR set <clave> <valor>";
    if (k == "callsign") {
      v.toUpperCase();
      if (ax25SinIndicativo(v.c_str()) || v.length() < 3 || !ax25ValidAddress(v.c_str()))
        return "ERR indicativo no valido: " + v;
      if (strcasecmp(v.c_str(), de) == 0) return "ERR ese es el tuyo";
    }
    String err;
    const String antes = valorDe(cfg, k.c_str());
    if (!cliTypedSet(nueva, k, v, err)) return "ERR " + err;
    // Se ensena el valor que ha QUEDADO, no el pedido: la configuracion recorta algunos.
    const String queda = valorDe(nueva, k.c_str());
    if (hecho.length()) hecho += ' ';
    hecho += k + "=" + queda;
    if (queda == antes) {
      hecho += "(ya)";
      continue;
    }
    copia(p.clave[p.n], sizeof(p.clave[0]), k.c_str());
    copia(p.valor[p.n], sizeof(p.valor[0]), v.c_str());
    p.n++;
    if (c == RemClave::APrueba) aPrueba = true;
  }
  if (hecho.length() == 0) return "ERR set <clave> <valor>";
  if (p.n == 0) return "SIN CAMBIO " + hecho;
  if (!aPrueba) {
    cfg = nueva;
    if (!storeSave(cfg)) return "ERR bateria baja: puesto sin grabar " + hecho;
    return "OK " + hecho;
  }
  if (!aplaza(Aplazada::AplicaPrueba)) return "ERR espera a que acabe lo anterior";
  copia(p.de, sizeof(p.de), de);
  p.activa = true;
  p.aplicada = false;
  return "A PRUEBA 10 min: " + hecho + ". Manda ok" +
         (pruebaTiene("callsign") ? String(" a ") + nueva.callsign : String(""));
}

String ejecuta(DigiConfig &cfg, const char *de, const String &orden) {
  const int sp = orden.indexOf(' ');
  String verbo = (sp < 0) ? orden : orden.substring(0, sp);
  String resto = (sp < 0) ? String("") : orden.substring(sp + 1);
  resto.trim();
  verbo.toLowerCase();

  switch (remVerbo(orden.c_str())) {
    case RemVerbo::No:
      return "ERR no se admite por radio: " + verbo;
    case RemVerbo::Lectura:
      if (verbo == "help")
        return "ping status bat rxlog ver set indicativo mute unmute beacon storm reboot "
               "ok cancela";
      if (verbo == "ver") {
        const String v = valorDe(cfg, resto.c_str());
        if (v.length() == 0 || remClaseDeAjuste(resto.c_str()) == RemClave::No)
          return "ERR ver <ajuste>";
        return resto + "=" + v;
      }
      return cliExecuteRemoto(cfg, verbo.c_str());
    case RemVerbo::Accion:
      if (verbo == "reboot") {
        if (resto != "confirm") return "ERR reboot confirm";
        return aplaza(Aplazada::Reinicia) ? "REINICIO" : "ERR espera a que acabe lo anterior";
      }
      if (verbo == "storm") {
        const long m = resto.toInt();
        if (m < 1 || m > 720) return "ERR storm <minutos 1..720>";
        gDuermeSegs = (uint32_t)m * 60u;
        if (!aplaza(Aplazada::Duerme)) return "ERR espera a que acabe lo anterior";
        return "ME DUERMO " + String((int)m) + " min y vuelvo";
      }
      return cliExecuteRemoto(cfg, verbo.c_str());
    case RemVerbo::Ajuste:
      if (verbo == "indicativo") return ordenSet(cfg, de, "callsign " + resto);
      return ordenSet(cfg, de, resto);
    case RemVerbo::Prueba:
      if (!gP.activa) return "No hay nada a prueba";
      if (verbo == "cancela") {
        if (!gP.aplicada) {
          gP.activa = false;
          if (gAplazada == Aplazada::AplicaPrueba) gAplazada = Aplazada::Nada;
          return "CANCELADO, no llego a ponerse";
        }
        return aplaza(Aplazada::DeshazPrueba) ? "CANCELADO, vuelvo a lo de antes"
                                              : "ERR espera a que acabe lo anterior";
      }
      if (!gP.aplicada) return "ERR todavia no esta puesto, repite el ok";
      if (gAplazada == Aplazada::DeshazPrueba) return "ERR ya se estaba deshaciendo";
      gP.activa = false;   // antes de grabar: si no, se grabaria el valor antiguo
      if (!storeSave(cfg)) {
        gP.activa = true;
        return "ERR bateria baja: no lo puedo grabar";
      }
      gP.aplicada = false;
      return "GRABADO. " + dondeEstoy(cfg);
  }
  return "ERR";
}

}  // namespace

namespace {
// Del generador del chip.
bool bytesAlAzar(uint8_t *b, size_t n) {
#ifndef BLE_FUERA
  // Con el Bluetooth en marcha el generador es del SoftDevice: se le pide a el, y si aun no ha
  // juntado bastantes se espera.
  if (nvmMandaSd()) {
    const uint32_t t0 = millis();
    while (sd_rand_application_vector_get(b, n) != 0)
      if (millis() - t0 > 1000u) return false;
  } else
#endif
#ifdef PLACA_ESP32
  {
    // Sin WiFi ni Bluetooth el generador necesita esta fuente de ruido para ser azar de verdad.
    // Con la WiFi en marcha el ruido lo pone ella, y tocar esto la estropearia.
    const bool sola = !igRedWifiEnMarcha();
    if (sola) bootloader_random_enable();
    esp_fill_random(b, n);
    if (sola) bootloader_random_disable();
  }
#else
  {
    NRF_RNG->CONFIG = 1;   // corrige el sesgo
    NRF_RNG->TASKS_START = 1;
    for (size_t i = 0; i < n; i++) {
      NRF_RNG->EVENTS_VALRDY = 0;
      const uint32_t t0 = millis();
      while (!NRF_RNG->EVENTS_VALRDY && millis() - t0 < 50) {}
      b[i] = (uint8_t)NRF_RNG->VALUE;
    }
    NRF_RNG->TASKS_STOP = 1;
  }
#endif
  return true;
}
}  // namespace

bool remotoAzar(uint8_t *b, size_t n) { return bytesAlAzar(b, n); }

void remotoInit() {
#ifndef PLACA_ESP32
  // random() en las nRF52 da SIEMPRE la misma serie si no se siembra: dos repetidores encendidos
  // a la vez "elegian" el mismo turno, y los numeros de mensaje se repetian en cada arranque.
  uint32_t semilla = 0;
  bytesAlAzar((uint8_t *)&semilla, sizeof(semilla));
  randomSeed(semilla ^ millis());
#endif
  memset(&gE, 0, sizeof(gE));
  gHueco = 0;
  bool hay = false;
  for (size_t h = 0; h < 2 * kPorPag; h++) {
    Estado e;
    flashLee(dirDe(h), &e, sizeof(e));
    if (e.magic != kMagic || e.crc != crcDe(e)) continue;
    if (hay && (int32_t)(e.seq - gE.seq) <= 0) continue;
    gE = e;
    gHueco = (h + 1) % (2 * kPorPag);
    hay = true;
  }
}

RemVisto remotoComprueba(const DigiConfig &cfg, const char *de, const RemOrden &o) {
  if (!cfg.remoteEnabled) return RemVisto::Apagado;
  if (!gE.hayClave) return RemVisto::SinClave;
  return remFirmaBuena(gE.clave, cfg.callsign, de, o) ? RemVisto::Buena : RemVisto::FirmaMala;
}

void remotoEntra(const char *de, const RemOrden &o) {
  if (gHayEntrante) return;
  copia(gEntranteDe, sizeof(gEntranteDe), de);
  gEntrante = o;
  gHayEntrante = true;
}

namespace {

// Ejecuta la orden y encola la respuesta.
void atiende(DigiConfig &cfg, const char *de, const RemOrden &o) {
  char cab[16];
  snprintf(cab, sizeof(cab), "R%lu ", (unsigned long)o.num);
  size_t h = 0;
  const RemTurno t = remTurno(gE.emisores, de, o.num, h);
  if (t == RemTurno::Repetida) {
    const bool laTengo = gUltNum == o.num && strcasecmp(gUltDe, de) == 0;
    aprsResponde(cfg, de, laTengo ? gUltTexto : String(cab) + "ya estaba hecha", true);
    return;
  }
  if (t == RemTurno::Vieja) {
    // Pasa al estrenar o borrar el nodo que manda. Se le da la orden tal cual hay que escribirla.
    aprsResponde(cfg, de, String(cab) + "ERR numero gastado, pon ahi: remoto num " +
                              String((unsigned long)gE.emisores[h].num), true);
    return;
  }
  if (t == RemTurno::Lleno) {
    aprsResponde(cfg, de, String(cab) + "ERR ya mandan 8 indicativos: cambia la clave", true);
    return;
  }
  // ★ PRIMERO se gasta el numero y LUEGO se ejecuta. Al reves, un `reboot` cuyo acuse se
  //   pierde reiniciaria el nodo en cada reintento. Y si no se puede apuntar, no se ejecuta.
  const RemEmisor antes = gE.emisores[h];
  copia(gE.emisores[h].call, sizeof(gE.emisores[h].call), de);
  gE.emisores[h].num = o.num;
  if (!guarda()) {
    gE.emisores[h] = antes;
    aprsResponde(cfg, de, String(cab) + "ERR no puedo grabar (bateria baja): no la hago", true);
    return;
  }
  flogLine("RX %s ORDEN %lu %s", de, (unsigned long)o.num, o.orden);
  gUltTexto = String(cab) + ejecuta(cfg, de, String(o.orden));
  copia(gUltDe, sizeof(gUltDe), de);
  gUltNum = o.num;
  aprsResponde(cfg, de, gUltTexto, true);
}

}  // namespace

void remotoTick(DigiConfig &cfg, uint32_t now) {
  if (gHayEntrante) {
    atiende(cfg, gEntranteDe, gEntrante);
    gHayEntrante = false;
    return;
  }
  // Lo aplazado espera a que salga la respuesta. Con tope: si la radio no puede transmitir,
  // la orden se cumple igual.
  if (gAplazada != Aplazada::Nada &&
      (!aprsRespuestasPendientes() || now - gAplazadaMs > 90000u) &&
      now - gAplazadaMs > 1500u) {
    const Aplazada a = gAplazada;
    gAplazada = Aplazada::Nada;
    switch (a) {
      case Aplazada::Reinicia:
        Serial.flush();
        NVIC_SystemReset();
        break;
      case Aplazada::Duerme:
        powerSleepTimed(cfg, gDuermeSegs);   // no vuelve: al despertar arranca de nuevo
        break;
      case Aplazada::DeshazPrueba:
        deshaz(cfg);
        break;
      case Aplazada::AplicaPrueba: {
        if (!gP.activa) break;
        static DigiConfig nueva;
        nueva = cfg;
        String err;
        bool ok = true;
        for (uint8_t i = 0; i < gP.n && ok; i++)
          ok = cliTypedSet(nueva, gP.clave[i], gP.valor[i], err);
        if (!ok) {
          gP.activa = false;
          aprsResponde(cfg, gP.de, "ERR no se ha puesto: " + err, true);
          break;
        }
        gP.antes = cfg;
        gP.nueva = nueva;
        cfg = nueva;
        gP.aplicada = true;
        gP.desdeMs = millis();
        ponEnMarcha(cfg);
        flogLine("EVT a prueba %s=%s", gP.clave[0], gP.valor[0]);
        displayPopup("CAMBIO A PRUEBA");
        // Con otro indicativo o en otra frecuencia hay que dar señales de vida: es la prueba
        // de que se le oye ahi, y un iGate solo entrega mensajes a quien ha oido antes.
        if (pruebaTocaRadio() || pruebaTiene("callsign"))
          aprsResponde(cfg, gP.de, "Soy " + dondeEstoy(cfg) + ". Manda ok en 10 min o vuelvo",
                       true);
        break;
      }
      case Aplazada::Nada:
        break;
    }
    return;
  }
  if (gP.activa && gP.aplicada && now - gP.desdeMs >= kPruebaMs) {
    const String de = gP.de;
    deshaz(cfg);
    flogLine("EVT prueba sin ok: deshecha");
    displayPopup("CAMBIO DESHECHO");
    aprsResponde(cfg, de, "Sin ok: vuelvo a ser " + dondeEstoy(cfg), true);
  }
}

void remotoAntesDeGuardar(JsonObject o) {
  if (!gP.activa || !gP.aplicada) return;
  JsonDocument a, n;
  configToJson(gP.antes, a.to<JsonObject>());
  configToJson(gP.nueva, n.to<JsonObject>());
  for (uint8_t i = 0; i < gP.n; i++) {
    const char *k = gP.clave[i];
    // Si alguien ha vuelto a cambiar ese mismo ajuste a mano durante la prueba, manda lo suyo.
    if (o[k] == n[k]) o[k] = a[k];
  }
}

void remotoBorraTodo() {
  gP.activa = gP.aplicada = false;
  gAplazada = Aplazada::Nada;
  memset(&gE, 0, sizeof(gE));
  nvmBorra(kPag[0]);
  nvmBorra(kPag[1]);
  gHueco = 0;
}

// ---------------------------------------------------------------------------
//  Ordenes del cable
// ---------------------------------------------------------------------------
namespace {

// Clave al azar: 100 bits, 20 letras.
bool claveAlAzar(char out[24]) {
  uint8_t b[13];
  if (!bytesAlAzar(b, sizeof(b))) return false;
  char t[24];
  remBase32(b, sizeof(b), t);
  size_t n = 0;
  for (size_t i = 0; i < 20; i++) {
    if (i && i % 5 == 0) out[n++] = '-';
    out[n++] = t[i];
  }
  out[n] = '\0';
  return true;
}

String huella() {
  char h[5];
  remHuella(gE.clave, h);
  return h;
}

}  // namespace

String remotoOrdenClave(const DigiConfig &cfg, const String &resto) {
  if (resto.length() == 0 || resto == "?") {
    String s = gE.hayClave ? "CLAVE puesta, huella " + huella() : String("CLAVE sin poner");
    s += cfg.remoteEnabled ? " | control remoto ON" : " | control remoto OFF (set remoteEnabled 1)";
    s += "\nclave nueva | clave <16 letras o mas> | clave borra confirm";
    return s;
  }
  String texto = resto;
  const bool nueva = (resto == "nueva");
  if (nueva) {
    char t[24];
    if (!claveAlAzar(t)) return "ERR no hay numeros al azar, repite";
    texto = t;
  }
  uint8_t k[kRemClave] = {0};
  if (resto == "borra") return "ERR clave borra confirm";
  const bool borra = (resto == "borra confirm");
  if (!borra && !remClaveDeTexto(texto.c_str(), k))
    return "ERR la clave lleva entre 16 y 64 letras o numeros";
  // La MISMA clave otra vez no toca los numeros gastados: ponerlos a cero permitiria repetir
  // ordenes viejas grabadas del aire.
  if (!borra && gE.hayClave && memcmp(k, gE.clave, sizeof(k)) == 0)
    return "CLAVE la misma que habia, huella " + huella();
  const Estado antes = gE;
  gE.hayClave = borra ? 0 : 1;
  memcpy(gE.clave, k, sizeof(k));
  memset(gE.emisores, 0, sizeof(gE.emisores));
  if (!guarda()) {
    gE = antes;
    return "ERR no se ha podido grabar (bateria baja)";
  }
  if (borra) return "CLAVE borrada: ya no se admiten ordenes firmadas";
  String s = "CLAVE puesta, huella " + huella();
  if (nueva) s += "\nAPUNTALA, no se vuelve a ensenar: " + texto;
  if (!cfg.remoteEnabled) s += "\nFalta: set remoteEnabled 1 (en el nodo que obedece)";
  return s;
}

String remotoOrdenRemoto(const DigiConfig &cfg, const String &resto) {
  if (resto.length() == 0 || resto == "?") {
    String s = "remoto <destino> <orden> | ej: remoto EA2OY-11 status";
    s += "\nclave " + (gE.hayClave ? huella() : String("sin poner"));
    s += " | mi numero " + String((unsigned long)gE.miNum);
    for (const RemEmisor &e : gE.emisores)
      if (e.call[0]) s += String("\n") + e.call + " va por " + String((unsigned long)e.num);
    if (gP.activa) s += String("\nA PRUEBA: ") + gP.clave[0] + "=" + gP.valor[0];
    return s;
  }
  const int sp = resto.indexOf(' ');
  if (sp <= 0) return "ERR remoto <destino> <orden>";
  String dest = resto.substring(0, sp);
  String orden = resto.substring(sp + 1);
  orden.trim();
  dest.toUpperCase();
  if (dest == "NUM") {
    const unsigned long n = strtoul(orden.c_str(), nullptr, 10);
    if (n <= gE.miNum || n > 4000000000ul) return "ERR el numero solo puede subir";
    const uint32_t antes = gE.miNum;
    gE.miNum = (uint32_t)n;
    if (!guarda()) {
      gE.miNum = antes;
      return "ERR no se ha podido grabar (bateria baja)";
    }
    return "OK la proxima orden lleva el " + String(n + 1);
  }
  if (!gE.hayClave) return "ERR este nodo no tiene clave (clave nueva)";
  if (!ax25ValidAddress(dest.c_str())) return "ERR destino no valido: " + dest;
  if (strcasecmp(dest.c_str(), cfg.callsign) == 0) return "ERR ese es este nodo";
  if (remVerbo(orden.c_str()) == RemVerbo::No) return "ERR esa orden no se admite por radio";
  if (gE.miNum >= 4000000000ul) return "ERR numeros agotados: cambia la clave";
  char t[kRemTextoMax + 1];
  if (!remCompone(gE.clave, dest.c_str(), cfg.callsign, gE.miNum + 1, orden.c_str(), t,
                  sizeof(t)))
    return "ERR orden demasiado larga o con caracteres raros";
  // El numero se gasta antes de salir al aire: no se firma dos veces con el mismo.
  gE.miNum++;
  if (!guarda()) {
    gE.miNum--;
    return "ERR no se ha podido grabar (bateria baja)";
  }
  const int16_t st = aprsSendMessage(cfg, dest.c_str(), t);
  String s = "REMOTO -> " + dest + " R" + String((unsigned long)gE.miNum) + " " + orden;
  s += (st == RADIOLIB_ERR_NONE) ? " (enviada)" : " (NO enviada, code=" + String((int)st) + ")";
  return s;
}
