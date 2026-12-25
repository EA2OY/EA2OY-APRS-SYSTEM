// igate_nucleo.cpp — ver igate_nucleo.h
// License: GPL-3.0
#include "igate_nucleo.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

bool igual(const char *a, const char *b) {
  for (; *a && *b; a++, b++)
    if (toupper((unsigned char)*a) != toupper((unsigned char)*b)) return false;
  return *a == *b;
}

// Una direccion de la cabecera: letras, cifras y guion, 9 como mucho; '*' solo al final.
bool direccion(const char *p, size_t n, char out[10], bool *conAsterisco = nullptr) {
  const bool ast = n > 0 && p[n - 1] == '*';
  if (ast) n--;
  if (conAsterisco) *conAsterisco = ast;
  else if (ast) return false;
  if (n == 0 || n > 9) return false;
  for (size_t i = 0; i < n; i++) {
    if (!isalnum((unsigned char)p[i]) && p[i] != '-') return false;
    out[i] = p[i];
  }
  out[n] = '\0';
  return true;
}

struct Cabecera {
  char de[10], destino[10];
  bool tcpip, vedada, conQ;
  size_t finDestino;   // donde acaba "DE>DESTINO"
  size_t fin;          // donde esta el ':'
};

// deRadio: un salto raro anula el paquete; lo que manda el servidor ya viene revisado.
bool cabecera(const char *t, size_t n, Cabecera &c, bool deRadio) {
  const char *dp = (const char *)memchr(t, ':', n);
  const char *mayor = dp ? (const char *)memchr(t, '>', (size_t)(dp - t)) : nullptr;
  if (!mayor || !direccion(t, (size_t)(mayor - t), c.de)) return false;
  c.fin = (size_t)(dp - t);
  c.tcpip = c.vedada = c.conQ = false;
  const char *p = mayor + 1;
  for (bool primera = true;; primera = false) {
    const char *coma = (const char *)memchr(p, ',', (size_t)(dp - p));
    const char *f = coma ? coma : dp;
    char a[10];
    bool ast = false;
    if (primera) {
      if (!direccion(p, (size_t)(f - p), c.destino)) return false;
      c.finDestino = (size_t)(f - t);
    } else {
      if (!direccion(p, (size_t)(f - p), a, &ast)) {
        if (deRadio) return false;
        a[0] = '\0';
      }
      if (igual(a, "TCPIP")) c.tcpip = true;
      if (igual(a, "TCPXX") || igual(a, "NOGATE") || igual(a, "RFONLY")) c.vedada = true;
      if (a[0] == 'q' && strlen(a) == 3) c.conQ = true;
    }
    if (!coma) return true;
    p = coma + 1;
  }
}

// El texto acaba en el primer fin de linea: lo que haya detras seria OTRA linea para el servidor.
size_t largoInfo(const char *p, size_t n) {
  size_t i = 0;
  while (i < n && p[i] != '\r' && p[i] != '\n' && p[i] != '\0') i++;
  return i;
}

bool sinIndicativo(const char *c) {
  return strncmp(c, "NOCALL", 6) == 0 || strncmp(c, "N0CALL", 6) == 0;
}

}  // namespace

bool igPasscodeBueno(const char *indicativo, const char *passcode) {
  if (!passcode[0]) return false;
  for (const char *p = passcode; *p; p++)
    if (!isdigit((unsigned char)*p)) return false;
  uint16_t h = 0x73E2;
  for (size_t i = 0; indicativo[i] && indicativo[i] != '-'; i++) {
    const uint16_t c = (uint16_t)toupper((unsigned char)indicativo[i]);
    h ^= (i & 1) ? c : (uint16_t)(c << 8);
  }
  return atol(passcode) == (long)(h & 0x7FFF);
}

size_t igSube(const char *t, size_t n, const char *nodo, bool dosSentidos, char *out, size_t max) {
  Cabecera c;
  if (!cabecera(t, n, c, true)) return 0;
  if (c.tcpip || c.vedada || c.conQ || sinIndicativo(c.de) || igual(c.de, nodo)) return 0;
  const char *info = t + c.fin + 1;
  const size_t ni = largoInfo(info, n - c.fin - 1);
  // '}': ya viene de Internet. '?': pregunta general, solo tiene sentido en la radio.
  if (ni == 0 || info[0] == '}' || info[0] == '?') return 0;
  const int k = snprintf(out, max, "%.*s,%s,%s:", (int)c.fin, t, dosSentidos ? "qAR" : "qAO", nodo);
  if (k <= 0 || (size_t)k + ni >= max) return 0;
  memcpy(out + k, info, ni);
  out[k + ni] = '\0';
  return (size_t)k + ni;
}

size_t igPropia(const char *t, size_t n, char *out, size_t max) {
  Cabecera c;
  if (!cabecera(t, n, c, true) || c.vedada || c.tcpip) return 0;
  const char *info = t + c.fin + 1;
  const size_t ni = largoInfo(info, n - c.fin - 1);
  if (ni == 0 || info[0] == '}' || info[0] == '?') return 0;
  const int k = snprintf(out, max, "%.*s,TCPIP*:", (int)c.finDestino, t);
  if (k <= 0 || (size_t)k + ni >= max) return 0;
  memcpy(out + k, info, ni);
  out[k + ni] = '\0';
  return (size_t)k + ni;
}

size_t igMeta(float rssi, float snr, uint8_t sf, float bwKhz, uint8_t cr, uint32_t hz, char *out,
              size_t max) {
  const long bps = lroundf((float)sf * bwKhz * 1000.0f / (float)(1UL << sf) * 4.0f / (float)cr);
  const int k = snprintf(out, max,
                         "#is2-meta rx_rssi_dbm=%ld rx_snr_db=%.1f rx_modem=2 rx_bitrate=%ld "
                         "rx_frequency=%lu",
                         lroundf(rssi), (double)snr, bps, (unsigned long)hz);
  return (k > 0 && (size_t)k < max) ? (size_t)k : 0;
}

bool igLee(const char *linea, IgLinea &l) {
  Cabecera c;
  if (!cabecera(linea, strlen(linea), c, false)) return false;
  memcpy(l.de, c.de, sizeof(l.de));
  memcpy(l.destino, c.destino, sizeof(l.destino));
  l.vedada = c.vedada;
  l.deInternet = c.tcpip;
  l.info = linea + c.fin + 1;
  return l.info[0] != '\0';
}

bool igMensaje(const char *info, char para[10], const char **texto) {
  if (info[0] != ':' || strlen(info) < 11 || info[10] != ':') return false;
  size_t n = 9;
  while (n > 0 && info[n] == ' ') n--;
  if (n == 0) return false;
  memcpy(para, info + 1, n);
  para[n] = '\0';
  *texto = info + 11;
  return true;
}

bool igEsDefinicion(const char *t) {
  static const char *const k[] = {"PARM.", "UNIT.", "EQNS.", "BITS."};
  for (const char *p : k)
    if (strncmp(t, p, 5) == 0) return true;
  return false;
}

size_t igARadio(const IgLinea &l, const char *nodo, const char *tocall, const char *ruta,
                char *out, size_t max) {
  const int k = snprintf(out, max, "%s>%s%s:}%s>%s,TCPIP,%s*:%s", nodo, tocall, ruta, l.de,
                         l.destino, nodo, l.info);
  return (k > 0 && (size_t)k < max) ? (size_t)k : 0;
}

void igSinAcentos(char *s) {
  // U+00C0..U+00FF, que en UTF-8 es C3 80..BF
  static const char k[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  char *d = s;
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    if (*p == 0xC3 && p[1] >= 0x80 && p[1] <= 0xBF) *d++ = k[*++p - 0x80];
    else if (*p == 0xC2 && (p[1] == 0xBF || p[1] == 0xA1)) *d++ = *++p == 0xBF ? '?' : '!';
    else *d++ = (char)*p;
  }
  *d = '\0';
}

IgLogin igLogin(const char *t, char *servidor, size_t max) {
  if (t[0] != '#') return IgLogin::Nada;
  if (strstr(t, "ort full") || strstr(t, "erver full")) return IgLogin::Lleno;
  if (!strstr(t, "logresp")) return IgLogin::Nada;
  if (strstr(t, "unverified")) return IgLogin::Malo;
  if (!strstr(t, "verified")) return IgLogin::Nada;
  const char *s = strstr(t, "server ");
  if (s && max) {
    s += 7;
    size_t n = strcspn(s, " ,\r\n");
    if (n >= max) n = max - 1;
    memcpy(servidor, s, n);
    servidor[n] = '\0';
  }
  return IgLogin::Bueno;
}

void IgOidas::apunta(const char *call, bool directa, uint32_t ms) {
  E *sitio = &e_[0];
  for (E &e : e_) {
    if (e.call[0] && igual(e.call, call)) {
      // La copia repetida llega justo detras de la directa: no borra que se la oye directamente.
      if (directa || ms - e.ms > 60000u) e.directa = directa;
      e.ms = ms;
      return;
    }
    if (sitio->call[0] && (!e.call[0] || ms - e.ms > ms - sitio->ms)) sitio = &e;
  }
  snprintf(sitio->call, sizeof(sitio->call), "%s", call);
  sitio->red = false;
  sitio->directa = directa;
  sitio->ms = ms;
}

int8_t IgOidas::oida(const char *call, uint32_t ms, uint32_t vigenciaMs) const {
  for (const E &e : e_)
    if (e.call[0] && igual(e.call, call)) return ms - e.ms > vigenciaMs ? 0 : e.directa ? 2 : 1;
  return 0;
}

uint8_t IgOidas::cuantas(uint32_t ms, uint32_t vigenciaMs) const {
  uint8_t n = 0;
  for (const E &e : e_) n += e.call[0] && ms - e.ms <= vigenciaMs;
  return n;
}

void IgOidas::enInternet(const char *call, uint32_t ms) {
  for (E &e : e_)
    if (e.call[0] && igual(e.call, call)) {
      e.red = true;
      e.redMs = ms;
      return;
    }
}

bool IgOidas::estaEnInternet(const char *call, uint32_t ms) const {
  for (const E &e : e_)
    if (e.call[0] && igual(e.call, call)) return e.red && ms - e.redMs <= kInternetMs;
  return false;
}

bool IgCedidos::cede(const char *autor, const char *info, uint32_t ms) {
  uint32_t h = 2166136261u;
  const char *const partes[] = {autor, info};
  for (const char *t : partes)
    for (; *t; t++) h = (h ^ (uint8_t)*t) * 16777619u;
  for (const E &e : e_)
    if (e.hash == h && ms - e.ms < 600000u) return false;
  e_[sig_] = {h, ms};
  sig_ = (uint8_t)((sig_ + 1) % 8);
  return true;
}

bool IgObjetos::toca(const char *info, uint32_t ms) {
  // ";NOMBRE   *" (9 fijos) o ")NOMBRE!" (de 3 a 9)
  char nom[10];
  size_t n = 0;
  const bool objeto = info[0] == ';';
  while (n < 9 && info[1 + n] && (objeto || (info[1 + n] != '!' && info[1 + n] != '_'))) {
    nom[n] = info[1 + n];
    n++;
  }
  nom[n] = '\0';
  if (n < 3 || !info[1 + n]) return false;
  E *sitio = &e_[0];
  for (E &e : e_) {
    if (e.nombre[0] && strcmp(e.nombre, nom) == 0) {
      if (ms - e.ms < 600000u) return false;
      sitio = &e;
      break;
    }
    if (sitio->nombre[0] && (!e.nombre[0] || ms - e.ms > ms - sitio->ms)) sitio = &e;
  }
  memcpy(sitio->nombre, nom, sizeof(nom));
  sitio->ms = ms;
  return true;
}

bool IgRitmo::permite(uint32_t ms, uint8_t reserva) {
  while (fichas_ < kMax && ms - llenaMs_ >= kCadaMs) {
    fichas_++;
    llenaMs_ += kCadaMs;
  }
  if (fichas_ >= kMax) llenaMs_ = ms;
  if (fichas_ <= reserva || (ultimaMs_ != 0 && ms - ultimaMs_ < kHuecoMs)) return false;
  fichas_--;
  ultimaMs_ = ms | 1u;
  return true;
}
