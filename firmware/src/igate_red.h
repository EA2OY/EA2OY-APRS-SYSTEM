// igate_red.h — la WiFi y la conexion con el servidor de APRS-IS.
// Va en su propia tarea: el bucle del nodo no espera nunca a la red, y la red no se corta
// mientras la radio transmite (que son segundos).
// License: GPL-3.0
#pragma once
#include <stddef.h>
#include <stdint.h>

struct IgRedAjustes {
  bool on;              // entrar en el servidor
  bool wifi;            // tener la WiFi puesta aunque no se haga de iGate (web_nodo.h)
  char red[2][33];
  char clave[2][65];
  char servidor[48];
  uint16_t puerto;
  char filtro[100];
  char indicativo[10];
  char passcode[6];
};

enum class IgFase : uint8_t { Apagado, SinWifi, SinServidor, Entrando, Listo, Rechazado, SoloWifi };

struct IgRedEstado {
  IgFase fase;
  char red[33];         // a cual esta conectado
  char ip[16];
  int8_t rssi;
  char servidor[16];    // con que nombre se ha presentado
  char motivo[48];      // por que no esta listo
  uint32_t desdeMs;     // desde cuando esta en esta fase
  uint32_t entradas;    // cuantas veces ha entrado en el servidor
  uint32_t latidoMs;    // la tarea sigue viva
};

void igRedPon(const IgRedAjustes &a);   // la primera vez que hace falta crea la tarea
IgRedEstado igRedEstado();
bool igRedManda(const char *texto, size_t n);   // false si no hay servidor: lo viejo no se guarda
bool igRedRecibe(char *out, size_t max);        // una linea del servidor (sin los "#")
bool igRedVacia();                              // ya ha salido todo
bool igRedWifiEnMarcha();

// La red que crea el propio nodo para configurarlo. `red` vacio = apagarla.
void igRedPropia(const char *red, const char *clave);
bool igRedPropiaLista();
// Alguien esta con la pagina: buscar ahora la WiFi de casa le cortaria (solo hay una radio).
void igRedNoMolestes(bool si);
