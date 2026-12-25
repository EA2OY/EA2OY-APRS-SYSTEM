// Las reglas del iGate (igate_nucleo.cpp), una a una.
#include <stdio.h>
#include <string.h>
#include "igate_nucleo.h"
static int mal = 0;
static void ok(const char *q, bool c, const char *x = "") { printf("%s %s%s%s\n", c ? "ok" : "MAL", q, c ? "" : " -> ", c ? "" : x); mal += !c; }
static char b[512];
static const char *sube(const char *t, bool dos = true) { b[0] = 0; igSube(t, strlen(t), "EA2OY-10", dos, b, sizeof b); return b; }
static bool es(const char *a, const char *c) { return strcmp(a, c) == 0; }
int main() {
  ok("passcode de N0CALL (ejemplo publico: 13023)", igPasscodeBueno("N0CALL", "13023"));
  ok("con SSID y en minusculas, el mismo", igPasscodeBueno("n0call-10", "13023"));
  ok("uno malo, vacio, -1 o con letras: no", !igPasscodeBueno("N0CALL", "13024") && !igPasscodeBueno("N0CALL", "") && !igPasscodeBueno("N0CALL", "-1") && !igPasscodeBueno("N0CALL", "13023x"));
  ok("sube con qAR", es(sube("EA1AAA-9>APLT00,WIDE1-1:!4249.00N/14038.00W>hola"), "EA1AAA-9>APLT00,WIDE1-1,qAR,EA2OY-10:!4249.00N/14038.00W>hola"), b);
  ok("solo escucha: qAO", es(sube("EA1AAA-9>APLT00:>x", false), "EA1AAA-9>APLT00,qAO,EA2OY-10:>x"), b);
  ok("ya repetido, con su asterisco", es(sube("EA1AAA-9>APLT00,EA2X-3*,WIDE2-1:>x"), "EA1AAA-9>APLT00,EA2X-3*,WIDE2-1,qAR,EA2OY-10:>x"), b);
  ok("los espacios del final se respetan", es(sube("EA1AAA>APLT00:>x  "), "EA1AAA>APLT00,qAR,EA2OY-10:>x  "), b);
  ok("un ':' dentro del texto no molesta", es(sube("EA1AAA>APLT00::EA2X     :a:b{1"), "EA1AAA>APLT00,qAR,EA2OY-10::EA2X     :a:b{1"), b);
  ok("un fin de linea dentro no cuela otra linea", es(sube("EA1AAA>APLT00:>x\r\nEA3ZZZ>APRS:>falso"), "EA1AAA>APLT00,qAR,EA2OY-10:>x"), b);
  ok("acentos (UTF-8) intactos", es(sube("EA1AAA>APLT00:>\xC3\xB1"), "EA1AAA>APLT00,qAR,EA2OY-10:>\xC3\xB1"), b);
  const char *no[] = {"EA1AAA>APLT00,TCPIP*:>x", "EA1AAA>APLT00,TCPXX*:>x", "EA1AAA>APLT00,NOGATE:>x", "EA1AAA>APLT00,WIDE1-1,RFONLY:>x",
                      "EA1AAA>APLT00,qAR,EA3X:>x", "EA1AAA>APLT00:}EA3X>APRS,TCPIP,EA1AAA*:>x", "EA1AAA>APLT00:?APRS?", "EA2OY-10>APL2OY:>yo",
                      "NOCALL>APLT00:>x", "N0CALL-7>APLT00:>x", "EA1AAA>APLT00:", "EA1AAA>APLT00", "EA1 AAA>APLT00:>x", "EA1AAAAAAA>APLT00:>x",
                      "EA1AAA>:>x", ">APRS:>x", "EA1AAA>APLT00,:>x", "EA1AAA>APLT00,A\x01" "B:>x"};
  for (const char *t : no) ok("no sube", !*sube(t), t);
  { char g[300]; strcpy(g, "EA1AAA>APLT00:>"); memset(g + 15, 'a', 240); g[255] = 0; char c[200]; ok("si no cabe, nada (no a medias)", igSube(g, 255, "EA2OY-10", true, c, sizeof c) == 0); }
  igPropia("EA2OY-10>APL2OY,WIDE1-1:=pos", 28, b, sizeof b); ok("lo nuestro, con TCPIP*", es(b, "EA2OY-10>APL2OY,TCPIP*:=pos"), b);
  ok("lo nuestro con RFONLY o de otro: no", !igPropia("EA2OY-10>APL2OY,RFONLY:=pos", 27, b, sizeof b) && !igPropia("EA2OY-10>APL2OY:}EA1A>A:x", 26, b, sizeof b));
  igMeta(-97.0f, 6.25f, 12, 125.0f, 5, 433775000, b, sizeof b);
  ok("is2-meta", es(b, "#is2-meta rx_rssi_dbm=-97 rx_snr_db=6.2 rx_modem=2 rx_bitrate=293 rx_frequency=433775000"), b);
  IgLinea l; const char *t; char p[10];
  ok("lee una linea del servidor", igLee("EA3X>APRS,TCPIP*,qAC,T2SPAIN::EA1AAA-9 :hola{1", l) && es(l.de, "EA3X") && l.deInternet && !l.vedada && igMensaje(l.info, p, &t) && es(p, "EA1AAA-9") && es(t, "hola{1"));
  ok("un salto raro del servidor no la tira", igLee("EA3X>APRS,qAI,20010DB8000000000000000000000001::EA1AAA   :a", l));
  ok("basura del servidor: no", !igLee("hola", l) && !igLee(":>,", l) && !igLee("EA3X>APRS:", l));
  ok("mensaje mal formado: no", !igMensaje(":CORTO:x", p, &t) && !igMensaje(":         :x", p, &t));
  ok("definiciones de telemetria", igEsDefinicion("EQNS.0,1") && !igEsDefinicion("PARMESANO"));
  igLee("EA3X>APRS,TCPIP*,qAC,T2SPAIN::EA1AAA-9 :hola{1", l); igARadio(l, "EA2OY-10", "APL2OY", ",WIDE1-1", b, sizeof b);
  ok("a la radio, como manda APRS", es(b, "EA2OY-10>APL2OY,WIDE1-1:}EA3X>APRS,TCPIP,EA2OY-10*::EA1AAA-9 :hola{1"), b);
  strcpy(b, "\xC2\xBF" "Ma\xC3\xB1" "ana, \xC3\x81" "vila?"); igSinAcentos(b); ok("sin acentos", es(b, "?Manana, Avila?"), b);
  char s[16] = "";
  ok("login bueno", igLogin("# logresp EA2OY-10 verified, server T2SPAIN", s, sizeof s) == IgLogin::Bueno && es(s, "T2SPAIN"), s);
  ok("login malo", igLogin("# logresp EA2OY-10 unverified, server T2SPAIN", s, sizeof s) == IgLogin::Malo);
  ok("servidor lleno", igLogin("# Port full", s, sizeof s) == IgLogin::Lleno);
  ok("un latido no es nada", igLogin("# aprsc 2.1.19 12 Dec", s, sizeof s) == IgLogin::Nada);
  { IgOidas o; o.apunta("EA1A", true, 1000); o.apunta("EA1A", false, 3000);
    ok("la copia repetida no borra que se oye directa", o.oida("ea1a", 4000, 60000) == 2);
    o.apunta("EA1A", false, 100000); ok("si ya solo llega repetida, repetida", o.oida("EA1A", 100001, 60000) == 1);
    ok("caduca", o.oida("EA1A", 100000 + 60001, 60000) == 0 && o.oida("EA9Z", 1, 60000) == 0);
    char c[10]; for (int i = 0; i < 60; i++) { snprintf(c, 10, "X%d", i); o.apunta(c, true, 200000 + i); }
    ok("con la lista llena se va la mas vieja", o.oida("X59", 200100, 60000) == 2 && !o.oida("X0", 200100, 60000) && o.cuantas(200100, 60000) == 48);
    IgOidas v; v.apunta("EA1A", true, 0xFFFFFF00u); ok("el reloj da la vuelta a los 49 dias", v.oida("EA1A", 500, 60000) == 2); }
  { IgOidas o; o.enInternet("EA1A", 5); ok("quien no se ha oido no se apunta", !o.estaEnInternet("EA1A", 6));
    o.apunta("EA1A", true, 10); o.enInternet("ea1a", 20); ok("tambien en Internet, 30 minutos", o.estaEnInternet("EA1A", 1800020) && !o.estaEnInternet("EA1A", 1800021)); }
  { IgCedidos c; ok("se cede la primera vez y no la segunda", c.cede("EA1A", ":X:a", 1) && !c.cede("EA1A", ":X:a", 60000) && c.cede("EA1B", ":X:a", 60000) && c.cede("EA1A", ":X:a", 700000)); }
  { IgObjetos o; ok("objeto: la primera si, la segunda no, a los 10 min si", o.toca(";REPE     *x", 5) && !o.toca(";REPE     *y", 599000) && o.toca(";REPE     *y", 600006));
    ok("otro objeto si; item tambien; roto no", o.toca(";OTRO     *x", 6) && o.toca(")ITEM!x", 7) && !o.toca(")ITEM_x", 8) && !o.toca(";RO", 9)); }
  { IgRitmo r; int n = 0; for (uint32_t m = 1000; m < 3601000; m += 100) n += r.permite(m);
    char x[30]; snprintf(x, 30, "%d", n); ok("en una hora, 300 paquetes y poco como mucho", n >= 300 && n <= 306, x);
    IgRitmo z; n = 0; for (uint32_t m = 1000; m < 41000; m += 4001) n += z.permite(m, 3);
    ok("los objetos dejan sitio a los mensajes", n <= 6 && z.permite(42000) && z.permite(46001) && z.permite(50002));
    IgRitmo q; ok("no van pegados", q.permite(1000) && !q.permite(2000) && q.permite(5001)); }
  return mal;
}
