// igate.h — el iGate visto desde el nodo: que se sube, que se baja y como va.
// Solo en las placas con WiFi (CON_IGATE). Las reglas, en igate_nucleo; la red, en igate_red.
// License: GPL-3.0
#pragma once
#include "pins_board.h"
#ifdef CON_IGATE
#include <ArduinoJson.h>
#include <time.h>

#include "config.h"

void igateTick(DigiConfig &cfg, uint32_t now);   // cada vuelta del bucle
bool igateListo();                               // dentro del servidor y con el passcode bueno
bool igateDigiDeRespaldo(const DigiConfig &cfg); // sin Internet hace de repetidor

// --- lo que se oye por radio ---
void igateOida(const char *call, const char *trama);
// Otro iGate ha bajado algo ("}AUTOR>...:info"): si es un mensaje que teniamos en espera, sobra.
void igateOyeOtroIgate(const char *call, const char *info);
void igateSube(const DigiConfig &cfg, const char *trama, size_t n, float rssi, float snr);

// --- lo que manda el propio nodo (se llama desde el embudo de emision) ---
enum class IgSalida : uint8_t { No, Subida, SoloInternet };   // SoloInternet: no gasta radio
IgSalida igateSalida(const DigiConfig &cfg, const char *trama, size_t n);
// Mientras exista, lo que se emita no se copia a Internet (respuestas a quien esta en la radio).
struct IgSoloRadio {
  IgSoloRadio();
  ~IgSoloRadio();
};
bool igateMandaMensaje(const char *desde, const char *tocall, const char *para, const char *texto);

// --- por donde se le contesta a cada uno: por donde escribio ---
void igateAnotaVia(const char *call, bool internet);
bool igatePorInternet(const char *call);

// Recien entrado en el servidor y sin haber dicho aun donde esta: una sola vez por entrada.
bool igateTocaPresentarse(const DigiConfig &cfg, uint32_t now);
void igateEsperaEnvios(uint32_t ms);   // antes de dormir
bool igateHora(struct tm *utc);        // hora de Internet

const char *igateFase();               // "listo", "sin WiFi"...
void igateTexto(char *out, size_t n);
void igateEstado(JsonObject o);
void igatePantalla(char lin[4][40]);
#endif
