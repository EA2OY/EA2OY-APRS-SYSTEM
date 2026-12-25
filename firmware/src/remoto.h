// remoto.h — control remoto firmado por radio: clave, numeros gastados y cambios a prueba.
//
// La firma y las listas de lo permitido estan en remoto_nucleo.h. Aqui esta lo que toca el
// aparato:
//   - la CLAVE y los NUMEROS GASTADOS, en su propia zona de flash (0xE5000/0xE6000). No
//     estan en DigiConfig a proposito: nada que lea la configuracion (`get`, la app, el
//     configurador) puede ensenarlos, y un factory_reset no los borra;
//   - LOS CAMBIOS A PRUEBA: un ajuste que puede dejarte sin nodo (frecuencia, indicativo,
//     potencia...) se aplica 10 minutos. Sin un `ok` firmado, vuelve solo a lo de antes.
//
// ★★ EL CAMBIO A PRUEBA VIVE SOLO EN LA MEMORIA ★★
//   Mientras no llega el `ok` no se graba. Por eso un reinicio, un cuelgue o quedarse sin
//   bateria a mitad de la prueba tambien devuelven el nodo a la configuracion buena, sin
//   que nadie tenga que hacer nada en el arranque. Y si durante la prueba se graba otra cosa
//   (un `mute`, un ajuste del menu), remotoAntesDeGuardar() escribe en la flash el valor
//   ANTIGUO de lo que esta a prueba.
// License: GPL-3.0

#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#include "config.h"
#include "remoto_nucleo.h"

bool remotoAzar(uint8_t *b, size_t n);   // azar de verdad, del chip
void remotoInit();   // solo LEE la flash: se puede llamar en el arranque

// ¿Se admite esta orden? Solo comprueba; no cambia nada.
enum class RemVisto : uint8_t { Buena, Apagado, SinClave, FirmaMala };
RemVisto remotoComprueba(const DigiConfig &cfg, const char *de, const RemOrden &o);

// Apunta una orden cuya firma ya se ha comprobado. La ejecuta remotoTick(), no quien la
// recibe: la recepcion cuelga de una pila de 4 KB y un cambio de configuracion pesa.
void remotoEntra(const char *de, const RemOrden &o);

// En cada vuelta del bucle: ejecuta la orden recibida, las acciones aplazadas (se contesta ANTES de reiniciar o de cambiar
// de frecuencia o de indicativo) y vencimiento de la prueba.
void remotoTick(DigiConfig &cfg, uint32_t now);

// Ordenes del cable: `clave ...` y `remoto ...`.
String remotoOrdenClave(const DigiConfig &cfg, const String &resto);
String remotoOrdenRemoto(const DigiConfig &cfg, const String &resto);

// La llama storeSave() con la configuracion que va a grabar.
void remotoAntesDeGuardar(JsonObject cfg);

void remotoBorraTodo();   // borrado total (storeWipe): tambien la clave
