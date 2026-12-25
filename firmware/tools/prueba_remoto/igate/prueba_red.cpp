// igate_red.cpp de verdad, contra el servidor simulado de prueba_igate.py. Ordenes por la entrada.
#define CON_IGATE 1
#include <Arduino.h>
#include "WiFi.h"
#include "igate_red.h"
uint32_t gReloj = 0;   // aqui el reloj es el de verdad (ver delay/millis abajo)
Stream Serial;
int leePin(uint32_t) { return 1; }
void enterUf2Dfu() {}
uint32_t readResetReason() { return 0; }
WiFiFalsa WiFi;
int main(int, char **v) {
  WSADATA w; WSAStartup(0x202, &w);
  static IgRedAjustes a = {};
  snprintf(a.servidor, sizeof a.servidor, "127.0.0.1");
  a.puerto = (uint16_t)atoi(v[1]);
  snprintf(a.indicativo, sizeof a.indicativo, "N0CALL-1"); snprintf(a.passcode, sizeof a.passcode, "13023");
  snprintf(a.filtro, sizeof a.filtro, "m/10");
  char l[600];
  while (fgets(l, sizeof l, stdin)) {
    l[strcspn(l, "\r\n")] = 0;
    char *x = strchr(l, ' '); if (x) *x++ = 0; else x = l + strlen(l);
    if (!strcmp(l, "red1")) snprintf(a.red[0], 33, "%s", x);
    else if (!strcmp(l, "clave1")) snprintf(a.clave[0], 65, "%s", x);
    else if (!strcmp(l, "red2")) snprintf(a.red[1], 33, "%s", x);
    else if (!strcmp(l, "clave2")) snprintf(a.clave[1], 65, "%s", x);
    else if (!strcmp(l, "pon")) { a.on = x[0] == '1'; igRedPon(a); }
    else if (!strcmp(l, "caida")) { WiFi.caida = x[0] == '1'; if (WiFi.caida) WiFi.estado = 0; }
    else if (!strcmp(l, "manda")) printf("%d\n", igRedManda(x, strlen(x)));
    else if (!strcmp(l, "lee")) { char b[512]; while (igRedRecibe(b, sizeof b)) printf("BAJA %s\n", b); }
    else if (!strcmp(l, "estado")) {
      const IgRedEstado e = igRedEstado();
      printf("ESTADO %d|%s|%s|%s|%u|%d\n", (int)e.fase, e.red, e.servidor, e.motivo, (unsigned)e.entradas, (int)igRedVacia());
    }
    printf(".\n"); fflush(stdout);
  }
  _exit(0);
}
