// placa_esp32.h — lo que en el ESP32 se hace de otra manera: corriente, bateria y dormir.
// License: GPL-3.0
#pragma once
#include "pins_board.h"
#ifdef PLACA_ESP32
#include <stdint.h>

// Primera cosa del arranque: corriente a la radio y la pantalla. Si el nodo dormia por
// bateria baja y aun no ha subido de lo acordado, SE VUELVE A DORMIR aqui y no regresa.
// true = acaba de despertar de ese sueno (toca anunciar que ha vuelto).
bool placaArranca();
float placaBateriaMv();      // 0 = no hay bateria
bool placaConCorriente();    // enchufada, o sin bateria puesta: en los dos casos no se duerme
void placaGps(bool on);
void placaCallaPerifericos();   // antes de dormir: corta pantalla, radio y GPS
// Duerme por bateria baja: cada 15 min mira la tension y vuelve cuando pasa de despiertaMv.
[[noreturn]] void placaDuermeBateria(uint16_t despiertaMv);
[[noreturn]] void placaDuermeSegundos(uint32_t s);
[[noreturn]] void placaApaga();   // hasta el RESET (en el T-Beam, su boton de encendido)
#endif
