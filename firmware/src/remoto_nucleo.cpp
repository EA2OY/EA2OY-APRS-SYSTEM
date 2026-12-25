// remoto_nucleo.cpp — ver remoto_nucleo.h. License: GPL-3.0

#include "remoto_nucleo.h"

#include <stdio.h>
#include <string.h>

namespace {

struct Sha {
  uint32_t h[8];
  uint8_t buf[64];
  size_t nBuf;
  uint64_t total;
};

const uint32_t kK[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4,
    0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe,
    0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f,
    0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc,
    0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
    0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116,
    0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
    0xc67178f2};

inline uint32_t gira(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

void bloque(Sha &s, const uint8_t *p) {
  uint32_t w[64];
  for (int i = 0; i < 16; i++)
    w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 |
           (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
  for (int i = 16; i < 64; i++) {
    const uint32_t a = gira(w[i - 15], 7) ^ gira(w[i - 15], 18) ^ (w[i - 15] >> 3);
    const uint32_t b = gira(w[i - 2], 17) ^ gira(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + a + w[i - 7] + b;
  }
  uint32_t v[8];
  memcpy(v, s.h, sizeof(v));
  for (int i = 0; i < 64; i++) {
    const uint32_t s1 = gira(v[4], 6) ^ gira(v[4], 11) ^ gira(v[4], 25);
    const uint32_t ch = (v[4] & v[5]) ^ (~v[4] & v[6]);
    const uint32_t t1 = v[7] + s1 + ch + kK[i] + w[i];
    const uint32_t s0 = gira(v[0], 2) ^ gira(v[0], 13) ^ gira(v[0], 22);
    const uint32_t mj = (v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]);
    const uint32_t t2 = s0 + mj;
    v[7] = v[6]; v[6] = v[5]; v[5] = v[4]; v[4] = v[3] + t1;
    v[3] = v[2]; v[2] = v[1]; v[1] = v[0]; v[0] = t1 + t2;
  }
  for (int i = 0; i < 8; i++) s.h[i] += v[i];
}

void shaIni(Sha &s) {
  static const uint32_t ini[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                  0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  memcpy(s.h, ini, sizeof(ini));
  s.nBuf = 0;
  s.total = 0;
}

void shaMete(Sha &s, const uint8_t *d, size_t n) {
  s.total += n;
  while (n--) {
    s.buf[s.nBuf++] = *d++;
    if (s.nBuf == 64) {
      bloque(s, s.buf);
      s.nBuf = 0;
    }
  }
}

void shaFin(Sha &s, uint8_t out[32]) {
  const uint64_t bits = s.total * 8;
  const uint8_t uno = 0x80, cero = 0;
  shaMete(s, &uno, 1);
  while (s.nBuf != 56) shaMete(s, &cero, 1);
  uint8_t l[8];
  for (int i = 0; i < 8; i++) l[i] = (uint8_t)(bits >> (56 - 8 * i));
  shaMete(s, l, 8);
  for (int i = 0; i < 32; i++) out[i] = (uint8_t)(s.h[i / 4] >> (24 - 8 * (i % 4)));
}

char mayus(char c) { return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }

bool igualSinMayus(const char *a, const char *b) {
  while (*a && *b) {
    if (mayus(*a) != mayus(*b)) return false;
    a++;
    b++;
  }
  return *a == *b;
}

bool enLista(const char *palabra, const char *const *lista, size_t n) {
  for (size_t i = 0; i < n; i++)
    if (igualSinMayus(palabra, lista[i])) return true;
  return false;
}
#define EN_LISTA(p, l) enLista(p, l, sizeof(l) / sizeof(l[0]))

// Primera palabra de un texto.
void primera(const char *t, char *out, size_t max) {
  size_t n = 0;
  while (t[n] && t[n] != ' ' && n + 1 < max) {
    out[n] = t[n];
    n++;
  }
  out[n] = '\0';
  if (t[n] && t[n] != ' ') out[0] = '\0';   // palabra larguisima: no es ninguna de las nuestras
}

bool textoValido(const char *s) {
  for (; *s; s++) {
    const unsigned char c = (unsigned char)*s;
    if (c < 0x20 || c > 0x7E || c == '{' || c == '|' || c == '~') return false;
  }
  return true;
}

void firma(const uint8_t clave[kRemClave], const char *destino, const char *origen,
           uint32_t num, const char *orden, char out[kRemFirma + 1]) {
  char m[12 + 12 + 12 + kRemTextoMax + 4];
  // Los indicativos en mayusculas: "ea2oy-7" y "EA2OY-7" son la misma estacion.
  size_t n = 0;
  for (size_t i = 0; destino[i] && i < 11; i++) m[n++] = mayus(destino[i]);
  m[n++] = '|';
  for (size_t i = 0; origen[i] && i < 11; i++) m[n++] = mayus(origen[i]);
  n += (size_t)snprintf(m + n, sizeof(m) - n, "|%lu|%s", (unsigned long)num, orden);
  uint8_t h[32];
  remHmac(clave, kRemClave, (const uint8_t *)m, n, h);
  remBase32(h, 5, out);
}

}  // namespace

void remSha256(const uint8_t *datos, size_t n, uint8_t out[32]) {
  Sha s;
  shaIni(s);
  shaMete(s, datos, n);
  shaFin(s, out);
}

void remHmac(const uint8_t *clave, size_t nClave, const uint8_t *datos, size_t n,
             uint8_t out[32]) {
  uint8_t k[64] = {0};
  if (nClave > 64) remSha256(clave, nClave, k);
  else memcpy(k, clave, nClave);
  uint8_t p[64];
  Sha s;
  for (int i = 0; i < 64; i++) p[i] = k[i] ^ 0x36;
  shaIni(s);
  shaMete(s, p, 64);
  shaMete(s, datos, n);
  shaFin(s, out);
  for (int i = 0; i < 64; i++) p[i] = k[i] ^ 0x5c;
  shaIni(s);
  shaMete(s, p, 64);
  shaMete(s, out, 32);
  shaFin(s, out);
}

void remBase32(const uint8_t *d, size_t n, char *out) {
  static const char abc[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
  uint32_t ac = 0;
  int bits = 0;
  for (size_t i = 0; i < n; i++) {
    ac = (ac << 8) | d[i];
    bits += 8;
    while (bits >= 5) {
      bits -= 5;
      *out++ = abc[(ac >> bits) & 31];
    }
    ac &= (1u << bits) - 1u;
  }
  if (bits > 0) *out++ = abc[(ac << (5 - bits)) & 31];
  *out = '\0';
}

bool remClaveDeTexto(const char *texto, uint8_t clave[kRemClave]) {
  char t[65];
  size_t n = 0;
  for (; *texto; texto++) {
    const unsigned char c = (unsigned char)*texto;
    if (c == ' ' || c == '-') continue;
    if (c < 0x21 || c > 0x7E || n + 1 >= sizeof(t)) return false;
    t[n++] = mayus((char)c);
  }
  t[n] = '\0';
  if (n < 16) return false;
  // Muchas vueltas a proposito: las firmas se oyen en el aire, y asi probar claves una a una
  // en un ordenador sale 2000 veces mas caro. En el nodo son unas decimas de segundo.
  uint8_t h[32];
  static const char sal[] = "APRS-EA2OY-REMOTO-1";
  remHmac((const uint8_t *)sal, sizeof(sal) - 1, (const uint8_t *)t, n, h);
  for (int i = 0; i < 1000; i++) remHmac((const uint8_t *)t, n, h, 32, h);
  memcpy(clave, h, kRemClave);
  return true;
}

void remHuella(const uint8_t clave[kRemClave], char out[5]) {
  uint8_t h[32];
  char b[kRemFirma + 1];
  remHmac(clave, kRemClave, (const uint8_t *)"huella", 6, h);
  remBase32(h, 5, b);
  memcpy(out, b, 4);
  out[4] = '\0';
}

bool remCompone(const uint8_t clave[kRemClave], const char *destino, const char *origen,
                uint32_t num, const char *orden, char *out, size_t max) {
  if (orden[0] == '\0' || orden[0] == ' ' || !textoValido(orden)) return false;
  if (orden[strlen(orden) - 1] == ' ') return false;
  if (strlen(orden) > kRemTextoMax) return false;
  char f[kRemFirma + 1];
  firma(clave, destino, origen, num, orden, f);
  const int n = snprintf(out, max, "#%lu %s %s", (unsigned long)num, f, orden);
  return n > 0 && (size_t)n < max && (size_t)n <= kRemTextoMax;
}

bool remSepara(const char *t, RemOrden &o) {
  if (t[0] != '#') return false;
  size_t i = 1;
  uint64_t v = 0;
  while (t[i] >= '0' && t[i] <= '9' && i <= 10) v = v * 10 + (uint64_t)(t[i++] - '0');
  if (i == 1 || v == 0 || v > 0xFFFFFFFFull || t[i] != ' ' || t[1] == '0') return false;
  i++;
  for (size_t k = 0; k < kRemFirma; k++, i++) {
    const char c = mayus(t[i]);
    if (!((c >= 'A' && c <= 'Z') || (c >= '2' && c <= '7'))) return false;
    o.firma[k] = c;
  }
  o.firma[kRemFirma] = '\0';
  if (t[i] != ' ') return false;
  i++;
  const size_t n = strlen(t + i);
  if (n == 0 || n > kRemTextoMax) return false;
  memcpy(o.orden, t + i, n + 1);
  o.num = (uint32_t)v;
  return true;
}

bool remFirmaBuena(const uint8_t clave[kRemClave], const char *destino, const char *origen,
                   const RemOrden &o) {
  char f[kRemFirma + 1];
  firma(clave, destino, origen, o.num, o.orden, f);
  uint8_t dif = 0;
  for (size_t i = 0; i < kRemFirma; i++) dif |= (uint8_t)(f[i] ^ o.firma[i]);
  return dif == 0;
}

RemTurno remTurno(const RemEmisor tabla[kRemEmisores], const char *origen, uint32_t num,
                  size_t &hueco) {
  hueco = kRemEmisores;
  for (size_t i = 0; i < kRemEmisores; i++) {
    if (tabla[i].call[0] == '\0') {
      if (hueco == kRemEmisores) hueco = i;
    } else if (igualSinMayus(tabla[i].call, origen)) {
      hueco = i;
      if (num > tabla[i].num) return RemTurno::Nueva;
      return num == tabla[i].num ? RemTurno::Repetida : RemTurno::Vieja;
    }
  }
  return hueco == kRemEmisores ? RemTurno::Lleno : RemTurno::Nueva;
}

RemVerbo remVerbo(const char *orden) {
  static const char *const lectura[] = {"ping", "status", "bat", "rxlog", "reset_reason",
                                        "ver", "help"};
  static const char *const accion[] = {"mute", "unmute", "beacon", "storm", "reboot"};
  static const char *const ajuste[] = {"set", "indicativo"};
  static const char *const prueba[] = {"ok", "cancela"};
  char p[24];
  primera(orden, p, sizeof(p));
  if (p[0] == '\0') return RemVerbo::No;
  if (EN_LISTA(p, lectura)) return RemVerbo::Lectura;
  if (EN_LISTA(p, accion)) return RemVerbo::Accion;
  if (EN_LISTA(p, ajuste)) return RemVerbo::Ajuste;
  if (EN_LISTA(p, prueba)) return RemVerbo::Prueba;
  return RemVerbo::No;
}

bool remLecturaSuelta(const char *texto) {
  static const char *const sueltas[] = {"ping", "status", "bat", "rxlog", "reset_reason"};
  return EN_LISTA(texto, sueltas);
}

RemClave remClaseDeAjuste(const char *c) {
  // Las claves distinguen mayusculas, como en la configuracion.
  static const char *const aPrueba[] = {
      "callsign", "frequency", "spreadingFactor", "signalBandwidth", "codingRate4", "power",
      "mode", "digiMode", "managers", "blacklist", "sleepCutMv", "sleepWakeMv", "path",
      "pathDigi", "pathTracker", "pathBoth", "trackerSleep",
      // Las claves de la WiFi y de APRS-IS no estan: por radio las leeria cualquiera.
      "igateOn", "aprsServer", "aprsPort", "aprsFilter"};
  static const char *const directa[] = {
      "comment", "commentEvery", "status", "symbol", "overlay", "posAmbiguity", "compressedPos",
      "beaconInterval", "latitude", "longitude", "cadActive", "sendBatteryTelemetry",
      "wxSensorActive", "telemetryIntervalMin", "wxIntervalMin", "heightCorrection",
      "temperatureCorrection", "chipTempOffset", "queriesEnabled", "msgRetries", "popups",
      "sceneAutoAdvance", "screenTimeoutSecs", "sleepMsg", "trackerIntervalSecs",
      "trackerMinDistanceM", "trackerMinSpacing", "smartBeaconPreset", "sendAltitude",
      "gpsEco", "gpsInDigi", "igMsgRf", "igObjRf", "igSoloInternet", "igRespaldo", "igMeta",
      "igOidaMin"};
  for (const char *k : aPrueba)
    if (strcmp(k, c) == 0) return RemClave::APrueba;
  for (const char *k : directa)
    if (strcmp(k, c) == 0) return RemClave::Directa;
  return RemClave::No;
}

bool remAjusteDeTexto(const char *c) {
  static const char *const texto[] = {"comment", "status", "sleepMsg", "managers", "blacklist",
                                      "aprsFilter"};
  for (const char *k : texto)
    if (strcmp(k, c) == 0) return true;
  return false;
}

size_t remTrocea(const char *t, char out[kRemTrozos][kRemTextoMax + 1]) {
  size_t n = 0;
  while (n < kRemTrozos) {
    while (*t == ' ') t++;
    size_t len = strlen(t);
    if (len == 0) break;
    if (len > kRemTextoMax) {
      len = kRemTextoMax;
      size_t corte = len;                    // t[len] existe: el texto es mas largo
      while (corte > 0 && t[corte] != ' ') corte--;
      if (corte >= kRemTextoMax / 2) len = corte;
    }
    for (size_t i = 0; i < len; i++) {
      // Lo que un mensaje APRS no admite se cambia por algo que se lea igual.
      char c = t[i];
      if (c == '|') c = '/';
      else if (c == '{') c = '(';
      else if (c == '~') c = '-';
      else if ((unsigned char)c < 0x20 || (unsigned char)c > 0x7E) c = ' ';
      out[n][i] = c;
    }
    out[n][len] = '\0';
    t += len;
    n++;
  }
  return n;
}
