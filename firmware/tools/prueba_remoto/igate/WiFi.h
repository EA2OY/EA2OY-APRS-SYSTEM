// WiFi de mentira y WiFiClient DE VERDAD (sockets de Windows): igate_red.cpp habla por TCP con
// el servidor simulado de prueba_igate.py. La "WiFi" se maneja desde prueba_red.cpp.
#pragma once
#undef INPUT
#include <winsock2.h>
#include <ws2tcpip.h>
#include <functional>
#include <thread>
#include <chrono>
typedef int BaseType_t;
#define pdPASS 1
inline BaseType_t xTaskCreatePinnedToCore(void (*f)(void *), const char *, int, void *p, int, void *, int) {
  std::thread(f, p).detach();
  return pdPASS;
}
enum { WL_IDLE_STATUS = 0, WL_CONNECTED = 3 };
enum { WIFI_REASON_ASSOC_LEAVE = 8, WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT = 15, WIFI_REASON_NO_AP_FOUND = 201,
       WIFI_REASON_AUTH_FAIL = 202, WIFI_REASON_HANDSHAKE_TIMEOUT = 204 };
enum { WIFI_AUTH_OPEN = 0, WIFI_AUTH_WPA_PSK = 2 };
enum { WIFI_STA = 1, WIFI_AP = 2, WIFI_AP_STA = 3, WIFI_OFF = 0, WIFI_ALL_CHANNEL_SCAN = 1, WIFI_CONNECT_AP_BY_SIGNAL = 0 };
enum { ARDUINO_EVENT_WIFI_STA_DISCONNECTED = 5 };
typedef int WiFiEvent_t;
struct WiFiEventInfo_t { struct { uint8_t reason; } wifi_sta_disconnected; };
inline void configTime(long, int, const char *, const char *) {}
struct IPAddress { uint8_t b[4]; IPAddress(int a, int c, int d, int e) : b{(uint8_t)a, (uint8_t)c, (uint8_t)d, (uint8_t)e} {} };
struct IPFalsa { String toString() { return "192.168.1.50"; } };
struct WiFiFalsa {
  volatile int estado = 0;
  volatile bool caida = false;
  std::function<void(int, WiFiEventInfo_t)> f;
  void onEvent(std::function<void(int, WiFiEventInfo_t)> g, int) { f = g; }
  void aviso(uint8_t r) { WiFiEventInfo_t i; i.wifi_sta_disconnected.reason = r; if (f) f(0, i); }
  void persistent(bool) {} void setAutoReconnect(bool) {}
  volatile int modo = 0;
  void mode(int m) { modo = m; if (!(m & 1)) estado = 0; }
  bool softAPConfig(IPAddress, IPAddress, IPAddress) { return true; }
  bool softAP(const char *r, const char *c, int, int, int) { printf("WIFI propia %s %s\n", r, c); fflush(stdout); modo |= 2; return strlen(c) >= 8; }
  bool softAPdisconnect(bool) { printf("WIFI propia fuera\n"); fflush(stdout); modo &= 1; return true; }
  void setScanMethod(int) {}
  void setSortMethod(int) {} void setMinSecurity(int) {}
  void setHostname(const char *n) { printf("WIFI nombre %s\n", n); }
  void disconnect(bool = false) { estado = 0; aviso(WIFI_REASON_ASSOC_LEAVE); }
  void begin(const char *s, const char *c) {
    printf("WIFI begin %s\n", s); fflush(stdout);
    if (caida || strcmp(s, "CASA") != 0) aviso(WIFI_REASON_NO_AP_FOUND);
    else if (!c || strcmp(c, "clavebuena") != 0) aviso(WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT);
    else estado = WL_CONNECTED;
  }
  int status() { return estado; }
  int RSSI() { return -61; }
  IPFalsa localIP() { return {}; }
};
extern WiFiFalsa WiFi;
class WiFiClient {
  SOCKET s_ = INVALID_SOCKET;
 public:
  int connect(const char *host, uint16_t puerto, int32_t) {
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(puerto); a.sin_addr.s_addr = inet_addr(host);
    s_ = socket(AF_INET, SOCK_STREAM, 0);
    if (::connect(s_, (sockaddr *)&a, sizeof a) != 0) { stop(); return 0; }
    return 1;
  }
  int available() { u_long n = 0; if (s_ == INVALID_SOCKET) return 0; ioctlsocket(s_, FIONREAD, &n); return (int)n; }
  int read(uint8_t *b, size_t n) { return recv(s_, (char *)b, (int)n, 0); }
  size_t write(const uint8_t *b, size_t n) { const int k = send(s_, (const char *)b, (int)n, 0); return k < 0 ? 0 : (size_t)k; }
  bool connected() {
    if (s_ == INVALID_SOCKET) return false;
    fd_set r; FD_ZERO(&r); FD_SET(s_, &r); timeval t = {0, 0};
    if (select(0, &r, nullptr, nullptr, &t) <= 0) return true;
    char c; return recv(s_, &c, 1, MSG_PEEK) > 0;
  }
  void stop() { if (s_ != INVALID_SOCKET) closesocket(s_); s_ = INVALID_SOCKET; }
};
