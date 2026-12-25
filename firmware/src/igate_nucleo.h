// igate_nucleo.h — las reglas del iGate, sin radio ni red: se prueban en el PC.
// Reglas de APRS-IS: www.aprs-is.net/IGateDetails.aspx. Formato #is2-meta y limitador de
// objetos: idea de CA2RXU (LoRa_APRS_iGate, GPL-3.0).
// License: GPL-3.0
#pragma once
#include <stddef.h>
#include <stdint.h>

// La clave de APRS-IS se calcula con el indicativo sin SSID: aqui solo se COMPRUEBA la que ha
// puesto el operador, para avisar de una errata antes de llamar al servidor.
bool igPasscodeBueno(const char *indicativo, const char *passcode);

// Lo oido por radio, listo para subir (sin fin de linea). 0 = no se sube.
// dosSentidos: tambien bajamos mensajes a la radio (qAR); si no, solo escuchamos (qAO).
size_t igSube(const char *trama, size_t n, const char *nodo, bool dosSentidos, char *out, size_t max);
// Un paquete NUESTRO, listo para subir (",TCPIP*"). 0 = no se sube.
size_t igPropia(const char *trama, size_t n, char *out, size_t max);
// "#is2-meta ...": con que senal se oyo. Va justo delante del paquete, en el mismo envio.
size_t igMeta(float rssi, float snr, uint8_t sf, float bwKhz, uint8_t cr, uint32_t hz, char *out,
              size_t max);

struct IgLinea {
  char de[10];
  char destino[10];
  bool vedada;        // TCPXX, NOGATE o RFONLY: no se pasa a la radio
  bool deInternet;    // quien lo mando estaba conectado a Internet (TCPIP)
  const char *info;   // dentro de la propia linea
};
bool igLee(const char *linea, IgLinea &l);
// ":DESTINATA:texto"
bool igMensaje(const char *info, char para[10], const char **texto);
bool igEsDefinicion(const char *texto);   // PARM. UNIT. EQNS. BITS.: telemetria, no es para nadie
// "NODO>TOCALL[,ruta]:}DE>DESTINO,TCPIP,NODO*:info". 0 = no cabe.
size_t igARadio(const IgLinea &l, const char *nodo, const char *tocall, const char *ruta,
                char *out, size_t max);
void igSinAcentos(char *s);   // la radio es de 7 bits: "manana" se lee, "ma..ana" no

enum class IgLogin : uint8_t { Nada, Bueno, Malo, Lleno };
IgLogin igLogin(const char *linea, char *servidor, size_t max);

// Las estaciones que se oyen por radio. Solo a ellas se les bajan mensajes.
class IgOidas {
 public:
  void apunta(const char *call, bool directa, uint32_t ms);
  // 0 = no se la oye; 1 = a traves de un repetidor; 2 = directamente
  int8_t oida(const char *call, uint32_t ms, uint32_t vigenciaMs) const;
  uint8_t cuantas(uint32_t ms, uint32_t vigenciaMs) const;
  // Tambien esta en Internet: sus mensajes ya le llegan, no se gasta radio (IGateDetails.aspx).
  void enInternet(const char *call, uint32_t ms);
  bool estaEnInternet(const char *call, uint32_t ms) const;
 private:
  static constexpr uint32_t kInternetMs = 1800000;   // como aprsc: 30 min
  struct E { char call[10]; bool directa, red; uint32_t ms, redMs; };
  E e_[48] = {};
};

// Cada objeto, una vez cada 10 minutos.
class IgObjetos {
 public:
  bool toca(const char *info, uint32_t ms);
 private:
  struct E { char nombre[10]; uint32_t ms; };
  E e_[24] = {};
};

// Un mensaje que ya ha bajado otro iGate no se repite, pero solo LA PRIMERA vez: si vuelve es que
// no hubo acuse, y a lo mejor al destinatario solo le llegamos nosotros.
class IgCedidos {
 public:
  bool cede(const char *autor, const char *info, uint32_t ms);
 private:
  struct E { uint32_t hash, ms; };
  E e_[8] = {};
  uint8_t sig_ = 0;
};

// Cuanto aire puede gastar Internet: 6 paquetes seguidos y luego uno cada 12 s.
class IgRitmo {
 public:
  bool permite(uint32_t ms, uint8_t reserva = 0);
 private:
  static constexpr uint8_t kMax = 6;
  static constexpr uint32_t kCadaMs = 12000, kHuecoMs = 4000;
  uint8_t fichas_ = kMax;
  uint32_t ultimaMs_ = 0, llenaMs_ = 0;
};
