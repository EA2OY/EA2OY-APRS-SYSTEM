// web_servidor.h — el servidor de la pagina de configuracion que lleva dentro el nodo.
// Va en su propia tarea, para que la pagina no se pare mientras la radio transmite. Solo mueve
// lineas: las ordenes las ejecuta el bucle del nodo, con el mismo protocolo que el cable.
// License: GPL-3.0
#pragma once
#include <stddef.h>
#include <stdint.h>

#include <string>

constexpr size_t kWebClaveMin = 8, kWebClaveMax = 32;

// `on` abre o cierra la puerta. La primera vez que hace falta crea la tarea.
void webServPon(bool on, const char *clave, const char *nodo);
// Con la red propia encendida contesta a los moviles que preguntan por Internet (portal
// cautivo), y quien entra por ella no tiene que poner la clave otra vez: ya la puso en la WiFi.
void webServRedPropia(bool on);

bool webServOrden(std::string &linea);   // la siguiente orden de la pagina
// Lo que el nodo contesta. nullptr = esperar a que se lo lleven.
size_t webServEscribe(const uint8_t *datos, size_t n, uint32_t esperaMs);
uint32_t webServUsoHace();               // ms desde que alguien uso la pagina (UINT32_MAX = nadie)
