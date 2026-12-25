// web_nodo.h — configurar el nodo por WiFi, sin cable: cuando se crea la red propia, cuando se
// apaga y como llegan las ordenes de la pagina al protocolo de siempre.
// Solo en las placas con WiFi (CON_IGATE). El servidor, en web_servidor; la WiFi, en igate_red.
// License: GPL-3.0
#pragma once
#include "pins_board.h"
#ifdef CON_IGATE
#include <ArduinoJson.h>

#include "config.h"

void webTick(DigiConfig &cfg, uint32_t now);   // cada vuelta del bucle, antes de atender ordenes
bool webPropia(const DigiConfig &cfg, bool on);   // boton, menu u orden. false = apagado en los ajustes
bool webPropiaEncendida();
bool webEnUso();                               // no es momento de dormirse
void webPantalla(char lin[4][40]);
// Por el cable, todo. Por radio lo oye cualquiera: ni la clave ni los datos de la casa.
enum class WebDi : uint8_t { Todo, SinClave, SoloPropia };
void webTexto(const DigiConfig &cfg, char *out, size_t n, WebDi que);
void webEstado(JsonObject o);
#endif
