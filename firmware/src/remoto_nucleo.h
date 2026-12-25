// remoto_nucleo.h — control remoto firmado: la parte que no toca el aparato.
//
// C++ puro, sin Arduino, para poder probarlo en el PC (tools/prueba_remoto).
//
// ★★ QUE ES UNA ORDEN FIRMADA ★★
//   En APRS el indicativo del remitente lo escribe cualquiera, asi que no demuestra nada.
//   Y cifrar no se puede (las comunicaciones de aficionado van en claro). Lo que si se
//   puede es FIRMAR: la orden viaja a la vista, con ocho letras que solo sabe calcular
//   quien tiene la clave.
//
//        #1043 K7QF2M9X set power 10
//         |    |        '-- la orden, tal cual
//         |    '-- firma: 40 bits de HMAC-SHA256, en base32
//         '-- numero de orden: solo sube, asi que una orden vieja no se puede repetir
//
//   LA FIRMA CUBRE: a quien va | quien la manda | el numero | la orden entera.
//   Cambiar cualquiera de las cuatro cosas la estropea.
// License: GPL-3.0

#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr size_t kRemClave = 32;        // bytes de la clave
constexpr size_t kRemFirma = 8;         // letras de la firma
constexpr size_t kRemTextoMax = 67;     // un mensaje APRS: 67 caracteres (APRS101 cap. 14)
constexpr size_t kRemTrozos = 3;        // una respuesta ocupa como mucho 3 mensajes

// --- criptografia (SHA-256 y HMAC de libro; comprobados con los ejemplos de las normas) ---
void remSha256(const uint8_t *datos, size_t n, uint8_t out[32]);
void remHmac(const uint8_t *clave, size_t nClave, const uint8_t *datos, size_t n,
             uint8_t out[32]);
void remBase32(const uint8_t *datos, size_t n, char *out);  // out: 8 letras por 5 bytes + NUL

// De lo que escribe el operador a la clave. Quita espacios y guiones y pasa a mayusculas,
// para que de igual copiarla "abcde-fghij" que "ABCDEFGHIJ". false = corta (< 16) o rara.
bool remClaveDeTexto(const char *texto, uint8_t clave[kRemClave]);

// Cuatro letras para comprobar que dos nodos tienen la MISMA clave sin ensenarla.
void remHuella(const uint8_t clave[kRemClave], char out[5]);

// --- la orden ---
struct RemOrden {
  uint32_t num;
  char firma[kRemFirma + 1];
  char orden[kRemTextoMax + 1];
};

// Escribe "#num FIRMA orden" en out (kRemTextoMax + 1). false = no cabe o trae caracteres
// que un mensaje APRS no admite ('{' '|' '~' y los no imprimibles).
bool remCompone(const uint8_t clave[kRemClave], const char *destino, const char *origen,
                uint32_t num, const char *orden, char *out, size_t max);

// Separa un texto recibido. false = no tiene la forma de una orden firmada.
bool remSepara(const char *texto, RemOrden &out);

bool remFirmaBuena(const uint8_t clave[kRemClave], const char *destino, const char *origen,
                   const RemOrden &o);

// --- numeros gastados: uno por remitente ---
// Por remitente y no uno solo: con dos nodos mandando (el de casa y el del coche) un numero
// comun dejaria mudo al que fuera por detras. No se desaloja a nadie cuando se llena: olvidar
// a un remitente permitiria repetir sus ordenes viejas. Se vacia al cambiar la clave.
constexpr size_t kRemEmisores = 8;
struct RemEmisor {
  char call[12];
  uint32_t num;
};
enum class RemTurno : uint8_t { Nueva, Repetida, Vieja, Lleno };
// `hueco` = donde apuntarla (Nueva) o donde esta (Repetida/Vieja).
RemTurno remTurno(const RemEmisor tabla[kRemEmisores], const char *origen, uint32_t num,
                  size_t &hueco);

// --- que se puede pedir ---
enum class RemVerbo : uint8_t { No, Lectura, Accion, Ajuste, Prueba };
// Clasifica la PRIMERA palabra. No = no se admite por radio, y no hay mas que hablar: es una
// lista de lo permitido, no de lo prohibido.
RemVerbo remVerbo(const char *orden);

// Lectura que se admite SIN firma (solo a los indicativos de la lista). El mensaje tiene que
// ser esa palabra y nada mas: "status" si, "status del rele" es una persona hablando.
bool remLecturaSuelta(const char *texto);

enum class RemClave : uint8_t { No, Directa, APrueba };
// Prueba = el ajuste puede dejarte sin nodo: se aplica 10 minutos y se deshace solo.
RemClave remClaseDeAjuste(const char *clave);
bool remAjusteDeTexto(const char *clave);   // su valor puede llevar espacios

// Parte un texto en mensajes de 67 como mucho, por los espacios. Devuelve cuantos.
size_t remTrocea(const char *texto, char out[kRemTrozos][kRemTextoMax + 1]);
