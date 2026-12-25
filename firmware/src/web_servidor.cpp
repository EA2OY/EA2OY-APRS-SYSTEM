// web_servidor.cpp — ver web_servidor.h
// License: GPL-3.0
#include "pins_board.h"
#ifdef CON_IGATE
#include "web_servidor.h"
#include "pagina_web.h"
#include "perro.h"
#include "remoto_nucleo.h"

#include <Arduino.h>
#include <errno.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <lwip/sockets.h>

#include <atomic>
#include <deque>
#include <mutex>

#ifndef WEB_PUERTO   // las pruebas en el PC usan otros
#define WEB_PUERTO 80
#define WEB_PUERTO_DNS 53
#define WEB_RED_PROPIA 0x04030200u   // 4.3.2.0/24
#define WEB_NOMBRE_PROPIO "4.3.2.1"
#endif

namespace {

constexpr uint32_t kRed = WEB_RED_PROPIA;
constexpr int kHuecos = 6;                 // conexiones a la vez
constexpr size_t kCabecera = 3072, kCuerpo = 4096, kTrozo = 6144;
constexpr size_t kAnillo = 12288;          // respuestas esperando a que la pagina las recoja
constexpr size_t kOrdenes = 12;
constexpr uint32_t kPeticionMs = 10000, kParadoMs = 20000, kEsperaMs = 12000;
constexpr uint32_t kLectorMs = 15000;      // sin preguntar este rato, esa pagina ya no esta
constexpr uint32_t kRetoMs = 60000, kCastigoMs = 30000;
constexpr int kFallos = 5;

std::mutex gM;   // guarda todo lo de este bloque
char gClave[kWebClaveMax + 1] = "", gNodo[12] = "";
std::deque<std::string> gOrdenes;
char *gAn = nullptr;
uint32_t gEscrito = 0;                     // bytes escritos desde el arranque
// `lee`: esta recogiendo respuestas, y por tanto se la espera si va atrasada.
struct Sesion { char llave[33]; uint32_t vistoMs, leido; bool lee; };
Sesion gSes[3] = {};

std::atomic<bool> gOn{false}, gPropia{false}, gUsada{false};
std::atomic<uint32_t> gUsoMs{0};

struct Reto { char n[33]; uint32_t ms; };
Reto gRetos[4] = {};
uint8_t gReto = 0;
int gFallados = 0;
uint32_t gCastigo = 0;

enum class Paso : uint8_t { Libre, Lee, Espera, Manda };
struct Hueco {
  Paso paso = Paso::Libre;
  int fd = -1;
  uint32_t ms = 0;             // ultimo movimiento
  std::string b;               // lo recibido; despues, lo que se manda
  size_t cuerpo = 0, falta = 0;   // donde empieza el cuerpo y cuanto mide
  bool cabeza = false;         // ya se ha leido la cabecera
  bool dentro = false, porPropia = false;
  int ses = -1;
  uint32_t desde = 0;
  const uint8_t *fijo = nullptr;   // detras de `b`, la pagina (esta en la flash)
  size_t nFijo = 0, dado = 0;
};
Hueco gH[kHuecos];
int gOye = -1, gDns = -1;

void hexa(const uint8_t *d, size_t n, char *o) {
  for (size_t i = 0; i < n; i++) snprintf(o + i * 2, 3, "%02x", d[i]);
}
void azar(char out[33]) {
  uint8_t r[16];
  esp_fill_random(r, sizeof(r));
  hexa(r, sizeof(r), out);
}
bool iguales(const char *a, const char *b) {   // tarda lo mismo acierte o no
  const size_t n = strlen(a);
  uint8_t d = n != strlen(b);
  for (size_t i = 0; i < n && !d; i++) d |= (uint8_t)(a[i] ^ b[i]);
  return d == 0;
}

void suelta(Hueco &h) {
  if (h.fd >= 0) lwip_close(h.fd);
  h = Hueco();
  h.b.shrink_to_fit();
}

void responde(Hueco &h, const char *estado, const char *tipo, const std::string &cuerpo,
              const char *extra = "") {
  char c[420];
  snprintf(c, sizeof(c),
           "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nCache-Control: no-store\r\n"
           "X-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\n%sConnection: close\r\n\r\n",
           estado, tipo, (unsigned)cuerpo.size(), extra);
  h.b = c;
  h.b += cuerpo;
  h.fijo = nullptr;
  h.nFijo = h.dado = 0;
  h.paso = Paso::Manda;
  h.ms = millis();
}
void json(Hueco &h, const char *estado, const char *cuerpo) {
  responde(h, estado, "application/json", cuerpo);
}

// Un campo de la cabecera, o "" si no viene.
std::string campo(const Hueco &h, const char *nombre) {
  const size_t n = strlen(nombre);
  size_t p = h.b.find("\r\n");
  while (p != std::string::npos && p + 2 < h.cuerpo) {
    p += 2;
    const size_t f = h.b.find("\r\n", p);
    if (f == std::string::npos) break;
    if (f > p + n && h.b[p + n] == ':' && strncasecmp(h.b.c_str() + p, nombre, n) == 0) {
      size_t v = p + n + 1;
      while (v < f && h.b[v] == ' ') v++;
      return h.b.substr(v, f - v);
    }
    p = f;
  }
  return "";
}

int sesionDe(const std::string &llave) {
  if (llave.size() != 32) return -1;
  std::lock_guard<std::mutex> l(gM);
  for (int i = 0; i < 3; i++)
    if (gSes[i].llave[0] && iguales(gSes[i].llave, llave.c_str())) {
      gSes[i].vistoMs = millis();
      gUsoMs = millis();
      gUsada = true;
      return i;
    }
  return -1;
}

void abreSesion(Hueco &h) {
  char r[96];
  {
    std::lock_guard<std::mutex> l(gM);
    int v = 0;   // la libre, o la que lleva mas tiempo sin usarse
    for (int i = 0; i < 3; i++) {
      if (!gSes[i].llave[0]) { v = i; break; }
      if (millis() - gSes[i].vistoMs > millis() - gSes[v].vistoMs) v = i;
    }
    azar(gSes[v].llave);
    gSes[v].vistoMs = millis();
    gSes[v].lee = false;
    snprintf(r, sizeof(r), "{\"ok\":true,\"llave\":\"%s\"}", gSes[v].llave);
  }
  gUsoMs = millis();
  gUsada = true;
  json(h, "200 OK", r);
}

// La clave no viaja: la pagina firma con ella un numero de un solo uso.
void entra(Hueco &h) {
  if (h.porPropia) return abreSesion(h);
  if (gCastigo && (int32_t)(gCastigo - millis()) > 0) {
    char r[64];
    snprintf(r, sizeof(r), "{\"ok\":false,\"espera\":%u}",
             (unsigned)((gCastigo - millis()) / 1000u + 1));
    return json(h, "429 Too Many Requests", r);
  }
  gCastigo = 0;
  const std::string c = h.b.substr(h.cuerpo);   // "<reto> <firma>"
  bool ok = false;
  if (c.size() == 32 + 1 + 64) {
    for (Reto &r : gRetos) {
      if (!r.n[0] || c.compare(0, 32, r.n) != 0) continue;
      if (millis() - r.ms < kRetoMs) {
        uint8_t f[32];
        char fh[65];
        {
          std::lock_guard<std::mutex> l(gM);
          if (gClave[0]) {
            remHmac((const uint8_t *)gClave, strlen(gClave), (const uint8_t *)r.n, 32, f);
            ok = true;
          }
        }
        if (ok) {
          hexa(f, 32, fh);
          ok = iguales(fh, c.c_str() + 33);
        }
      }
      r.n[0] = '\0';
      break;
    }
  }
  if (ok) {
    gFallados = 0;
    return abreSesion(h);
  }
  if (++gFallados >= kFallos) {
    gFallados = 0;
    gCastigo = (millis() + kCastigoMs) | 1u;
  }
  json(h, "403 Forbidden", "{\"ok\":false}");
}

// Lo que haya nuevo para esa pagina. false = nada todavia.
bool recoge(Hueco &h) {
  std::string s;
  char x[64];
  {
    std::lock_guard<std::mutex> l(gM);
    if (h.desde == gEscrito || !gAn) return false;
    uint32_t hay = gEscrito - h.desde;
    bool perdido = false;
    if (hay > kAnillo) {
      hay = gEscrito < kAnillo ? gEscrito : (uint32_t)kAnillo;
      h.desde = gEscrito - hay;
      perdido = true;
    }
    if (hay > kTrozo) hay = kTrozo;
    s.reserve(hay);
    const size_t i = h.desde % kAnillo, a = kAnillo - i < hay ? kAnillo - i : hay;
    s.append(gAn + i, a);
    s.append(gAn, hay - a);
    h.desde += hay;
    snprintf(x, sizeof(x), "X-Hasta: %lu\r\n%s", (unsigned long)h.desde,
             perdido ? "X-Perdido: 1\r\n" : "");
  }
  responde(h, "200 OK", "text/plain; charset=utf-8", s, x);
  return true;
}
void nadaNuevo(Hueco &h) {
  char x[32];
  snprintf(x, sizeof(x), "X-Hasta: %lu\r\n", (unsigned long)h.desde);
  responde(h, "200 OK", "text/plain; charset=utf-8", "", x);
}

void pagina(Hueco &h) {
  size_t n = 0;
  const uint8_t *p = paginaWeb(n);
  char et[40], c[400];
  snprintf(et, sizeof(et), "\"%s\"", PAGINA_WEB_MARCA);
  if (campo(h, "If-None-Match") == et) {
    snprintf(c, sizeof(c), "HTTP/1.1 304 Not Modified\r\nETag: %s\r\nConnection: close\r\n\r\n", et);
    p = nullptr;
    n = 0;
  } else {
    snprintf(c, sizeof(c),
             "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Encoding: gzip\r\n"
             "Content-Length: %u\r\nCache-Control: no-cache\r\nETag: %s\r\nX-Frame-Options: DENY\r\n"
             "Connection: close\r\n\r\n", (unsigned)n, et);
  }
  h.b = c;
  h.fijo = p;
  h.nFijo = n;
  h.dado = 0;
  h.paso = Paso::Manda;
  h.ms = millis();
}

void atiende(Hueco &h) {
  const size_t e1 = h.b.find(' '), e2 = h.b.find(' ', e1 + 1);
  const std::string que = h.b.substr(0, e1);
  std::string ruta = h.b.substr(e1 + 1, e2 - e1 - 1), con;
  const size_t q = ruta.find('?');
  if (q != std::string::npos) { con = ruta.substr(q + 1); ruta.resize(q); }
  const bool get = que == "GET", post = que == "POST";
  if (!get && !post) return json(h, "405 Method Not Allowed", "{\"ok\":false}");

  if (ruta.compare(0, 5, "/api/") == 0) {
    if (get && ruta == "/api/reto") {
      Reto &r = gRetos[gReto++ % 4];
      azar(r.n);
      r.ms = millis();
      char c[128], nodo[12];
      {
        std::lock_guard<std::mutex> l(gM);
        snprintf(nodo, sizeof(nodo), "%s", gNodo);
      }
      snprintf(c, sizeof(c), "{\"kacho\":1,\"nodo\":\"%s\",\"libre\":%s,\"reto\":\"%s\"}", nodo,
               h.porPropia ? "true" : "false", r.n);
      return json(h, "200 OK", c);
    }
    if (post && ruta == "/api/entra") return entra(h);
    if (!h.dentro) return json(h, "401 Unauthorized", "{\"ok\":false}");
    if (post && ruta == "/api/orden") {
      std::lock_guard<std::mutex> l(gM);
      // Una linea, una orden: con dos dentro no se sabria cual ha contestado.
      std::string o = h.b.substr(h.cuerpo);
      while (!o.empty() && (o.back() == '\n' || o.back() == '\r')) o.pop_back();
      if (o.empty() || o.find('\n') != std::string::npos)
        return json(h, "400 Bad Request", "{\"ok\":false}");
      if (gOrdenes.size() >= kOrdenes) return json(h, "503 Service Unavailable", "{\"ok\":false}");
      gOrdenes.push_back(std::move(o));
      return json(h, "200 OK", "{\"ok\":true}");
    }
    if (get && ruta == "/api/sale") {
      {
        std::lock_guard<std::mutex> l(gM);
        const size_t d = con.find("desde=");
        h.desde = d == std::string::npos ? gEscrito
                                         : (uint32_t)strtoul(con.c_str() + d + 6, nullptr, 10);
        if (h.desde > gEscrito) h.desde = gEscrito;
        gSes[h.ses].leido = h.desde;
        gSes[h.ses].lee = true;
      }
      if (con.find("desde=") == std::string::npos) return nadaNuevo(h);   // para saber por donde va
      if (!recoge(h)) {
        h.paso = Paso::Espera;
        h.ms = millis();
      }
      return;
    }
    return json(h, "404 Not Found", "{\"ok\":false}");
  }
  // Los moviles preguntan por paginas conocidas para saber si hay Internet: se les manda aqui.
  if (get && gPropia && campo(h, "Host") != WEB_NOMBRE_PROPIO && h.porPropia)
    return responde(h, "302 Found", "text/plain", "", "Location: http://" WEB_NOMBRE_PROPIO "/\r\n");
  if (get && ruta == "/") return pagina(h);
  if (get && h.porPropia && ruta != "/favicon.ico")
    return responde(h, "302 Found", "text/plain", "", "Location: http://" WEB_NOMBRE_PROPIO "/\r\n");
  json(h, "404 Not Found", "{\"ok\":false}");
}

bool enPropia(uint32_t ip) { return (ntohl(ip) & 0xFFFFFF00u) == kRed; }

void lee(Hueco &h) {
  char t[1024];
  const int n = lwip_recv(h.fd, t, sizeof(t), 0);
  if (n == 0 || (n < 0 && errno != EWOULDBLOCK && errno != EAGAIN)) return suelta(h);
  if (n < 0) return;
  h.ms = millis();
  h.b.append(t, (size_t)n);
  if (!h.cabeza) {
    const size_t f = h.b.find("\r\n\r\n");
    if (f == std::string::npos || f > kCabecera) {
      if (h.b.size() > kCabecera) suelta(h);
      return;
    }
    h.cabeza = true;
    h.cuerpo = f + 4;
    const std::string l = campo(h, "Content-Length");
    h.falta = (size_t)strtoul(l.c_str(), nullptr, 10);
    // Entrar sin clave, solo con la direccion de siempre: una pagina de fuera que se haga pasar
    // por el nodo llega con otro nombre.
    if (h.porPropia && campo(h, "Host") != WEB_NOMBRE_PROPIO) {
      if (h.b.compare(0, 9, "GET /api/") == 0 || h.b.compare(0, 5, "POST ") == 0) h.porPropia = false;
    }
    h.ses = sesionDe(campo(h, "X-Llave"));
    h.dentro = h.ses >= 0;
    if (h.falta > (h.dentro ? kCuerpo : 200u)) return suelta(h);
  }
  if (h.b.size() < h.cuerpo + h.falta) return;
  h.b.resize(h.cuerpo + h.falta);
  atiende(h);
}

void manda(Hueco &h) {
  for (int v = 0; v < 4; v++) {
    const bool cab = h.dado < h.b.size();
    const char *p = cab ? h.b.data() + h.dado : (const char *)h.fijo + (h.dado - h.b.size());
    size_t n = cab ? h.b.size() - h.dado : h.b.size() + h.nFijo - h.dado;
    if (n == 0) return suelta(h);
    if (n > 2872) n = 2872;
    const int k = lwip_send(h.fd, p, n, 0);
    if (k < 0) {
      if (errno != EWOULDBLOCK && errno != EAGAIN) suelta(h);
      return;
    }
    h.dado += (size_t)k;
    h.ms = millis();
  }
}

void sinBloqueo(int fd) {
  int si = 1;
  lwip_ioctl(fd, FIONBIO, &si);
}

void acepta() {
  sockaddr_in de = {}, yo = {};
  socklen_t nde = sizeof(de), nyo = sizeof(yo);
  Hueco *h = nullptr;
  for (Hueco &x : gH)
    if (x.paso == Paso::Libre) { h = &x; break; }
  if (!h) {
    // Los navegadores abren conexiones por si acaso: la que no ha dicho nada deja su sitio.
    for (Hueco &x : gH)
      if (x.paso == Paso::Lee && x.b.empty() && (!h || millis() - x.ms > millis() - h->ms)) h = &x;
    if (!h) return;
    suelta(*h);
  }
  const int fd = lwip_accept(gOye, (sockaddr *)&de, &nde);
  if (fd < 0) return delay(20);
  sinBloqueo(fd);
  int si = 1;
  lwip_setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &si, sizeof(si));
  h->fd = fd;
  h->paso = Paso::Lee;
  h->ms = millis();
  h->porPropia = gPropia && enPropia(de.sin_addr.s_addr) &&
                 lwip_getsockname(fd, (sockaddr *)&yo, &nyo) == 0 && enPropia(yo.sin_addr.s_addr);
}

// A cualquier nombre, la direccion del nodo. Solo a quien esta en la red propia.
void dns() {
  uint8_t p[300];
  sockaddr_in de = {};
  socklen_t nde = sizeof(de);
  const int n = lwip_recvfrom(gDns, p, 256, 0, (sockaddr *)&de, &nde);
  if (n < 17 || !enPropia(de.sin_addr.s_addr)) return;
  if ((p[2] & 0xF8) || p[4] || p[5] != 1) return;   // una pregunta normal, y solo una
  int i = 12;
  while (i < n && p[i]) i += p[i] + 1;
  if (i + 5 > n) return;
  const bool a = p[i + 1] == 0 && p[i + 2] == 1;    // de las demas clases no hay nada
  i += 5;
  p[2] = 0x84 | (p[2] & 1);
  p[3] = 0;
  memset(p + 6, 0, 6);
  if (a) {
    p[7] = 1;
    const uint8_t r[] = {0xC0, 12, 0, 1, 0, 1, 0, 0, 0, 5, 0, 4,
                         (uint8_t)(kRed >> 24), (uint8_t)(kRed >> 16), (uint8_t)(kRed >> 8), 1};
    memcpy(p + i, r, sizeof(r));
    i += (int)sizeof(r);
  }
  lwip_sendto(gDns, p, (size_t)i, 0, (sockaddr *)&de, nde);
}

int abre(int tipo, uint16_t puerto) {
  const int fd = lwip_socket(AF_INET, tipo, 0);
  if (fd < 0) return -1;
  int si = 1;
  lwip_setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &si, sizeof(si));
  sockaddr_in a = {};
  a.sin_family = AF_INET;
  a.sin_port = htons(puerto);
  a.sin_addr.s_addr = htonl(INADDR_ANY);
  if (lwip_bind(fd, (sockaddr *)&a, sizeof(a)) != 0 || (tipo == SOCK_STREAM && lwip_listen(fd, 4) != 0)) {
    lwip_close(fd);
    return -1;
  }
  sinBloqueo(fd);
  return fd;
}

void cierra(int &fd) {
  if (fd >= 0) lwip_close(fd);
  fd = -1;
}

void vuelta() {
  if (!gOn) {
    if (gOye >= 0) {
      cierra(gOye);
      for (Hueco &h : gH) suelta(h);
      std::lock_guard<std::mutex> l(gM);
      gOrdenes.clear();
      memset(gSes, 0, sizeof(gSes));
    }
    cierra(gDns);
    delay(200);
    return;
  }
  if (gOye < 0) gOye = abre(SOCK_STREAM, WEB_PUERTO);
  if (gPropia && gDns < 0) gDns = abre(SOCK_DGRAM, WEB_PUERTO_DNS);
  if (!gPropia) cierra(gDns);
  if (gOye < 0) { delay(1000); return; }

  fd_set r, w;
  FD_ZERO(&r);
  FD_ZERO(&w);
  int max = gOye;
  bool sitio = false;
  for (Hueco &h : gH) {
    if (h.paso == Paso::Libre || (h.paso == Paso::Lee && h.b.empty())) sitio = true;
    if (h.paso == Paso::Lee || h.paso == Paso::Espera) FD_SET(h.fd, &r);
    if (h.paso == Paso::Manda) FD_SET(h.fd, &w);
    if (h.fd > max) max = h.fd;
  }
  if (sitio) FD_SET(gOye, &r);
  if (gDns >= 0) FD_SET(gDns, &r);
  if (gDns > max) max = gDns;
  timeval t = {0, 30000};
  if (lwip_select(max + 1, &r, &w, nullptr, &t) < 0) {   // uno de los nuestros se ha roto
    for (Hueco &h : gH) suelta(h);
    cierra(gOye);
    cierra(gDns);
    delay(200);
    return;
  }
  for (Hueco &h : gH) {
    if (h.paso == Paso::Libre) continue;
    const uint32_t hace = millis() - h.ms;
    if (h.paso == Paso::Manda) {
      if (FD_ISSET(h.fd, &w)) manda(h);
      else if (hace > kParadoMs) suelta(h);
    } else if (h.paso == Paso::Lee) {
      if (FD_ISSET(h.fd, &r)) lee(h);
      else if (hace > kPeticionMs) suelta(h);
    } else {
      char c;
      if (FD_ISSET(h.fd, &r) && lwip_recv(h.fd, &c, 1, 0) <= 0) suelta(h);   // ha cerrado
      else if (!recoge(h) && hace > kEsperaMs) nadaNuevo(h);
    }
  }
  if (sitio && FD_ISSET(gOye, &r)) acepta();
  if (gDns >= 0 && FD_ISSET(gDns, &r)) dns();
  delay(1);   // con mucho trafico, el nucleo tambien tiene que respirar
}

void tarea(void *) {
  while (true) vuelta();
}

// Lo que le falta por leer a la pagina mas atrasada de las que siguen ahi. Con gM cogido.
uint32_t atraso() {
  uint32_t m = 0;
  for (Sesion &s : gSes) {
    if (s.lee && millis() - s.vistoMs > kLectorMs) s.lee = false;
    if (s.lee && gEscrito - s.leido > m) m = gEscrito - s.leido;
  }
  return m;
}

}  // namespace

void webServPon(bool on, const char *clave, const char *nodo) {
  static bool creada = false;
  {
    std::lock_guard<std::mutex> l(gM);
    if (strcmp(gClave, clave) != 0) memset(gSes, 0, sizeof(gSes));   // clave nueva: todos fuera
    snprintf(gClave, sizeof(gClave), "%s", clave);
    snprintf(gNodo, sizeof(gNodo), "%s", nodo);
    if (on && !gAn) gAn = (char *)malloc(kAnillo);
    if (!gAn) on = false;
  }
  gOn = on;
  if (on && !creada)
    creada = xTaskCreatePinnedToCore(tarea, "web", 8192, nullptr, 1, nullptr, 0) == pdPASS;
}

void webServRedPropia(bool on) { gPropia = on; }

bool webServOrden(std::string &linea) {
  std::lock_guard<std::mutex> l(gM);
  if (gOrdenes.empty()) return false;
  linea.swap(gOrdenes.front());
  gOrdenes.pop_front();
  return true;
}

size_t webServEscribe(const uint8_t *datos, size_t n, uint32_t esperaMs) {
  if (!gOn) return 0;
  const uint32_t t0 = millis();
  size_t hecho = 0;
  while (true) {
    {
      std::lock_guard<std::mutex> l(gM);
      if (!gAn) return hecho;
      const uint32_t a = atraso();
      if (!datos && a == 0) return 0;
      if (datos) {
        size_t cabe = a < kAnillo ? kAnillo - a : 0;
        if (cabe > n - hecho) cabe = n - hecho;
        for (size_t i = 0; i < cabe; i++) gAn[(gEscrito + i) % kAnillo] = (char)datos[hecho + i];
        gEscrito += (uint32_t)cabe;
        hecho += cabe;
        if (hecho == n) return n;
      }
      if (millis() - t0 >= esperaMs) {
        if (!datos) return 0;
        // A la que tiene esto atascado no se la espera mas, hasta que vuelva a preguntar.
        for (Sesion &s : gSes)
          if (gEscrito - s.leido >= kAnillo) s.lee = false;
      }
    }
    perroCome();
    delay(5);
  }
}

uint32_t webServUsoHace() {
  if (!gUsada) return UINT32_MAX;
  const uint32_t uso = gUsoMs;   // antes que la hora: la otra tarea puede estar apuntandola ahora
  return millis() - uso;
}

#endif  // CON_IGATE
