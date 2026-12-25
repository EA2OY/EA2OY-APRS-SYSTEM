// nvm.cpp por los dos caminos: por registro y pidiendoselo a un SoftDevice de mentira.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "nrf.h"
#include "nrf_sdm.h"
#include "nvm.h"
Nvmc gN;
static uint32_t gMs = 0, gFinMs = 0, gFallos = 0, gOps = 0; static bool gSd = false, gMudo = false; static int gReinicios = 0;
struct { bool hay, borra; uint32_t dir; const uint32_t *p; uint32_t n; } gOp;
static void avanza(uint32_t ms) {
  gMs += ms;
  if (gOp.hay && gMs >= gFinMs && !gMudo) {
    gOp.hay = false;
    if (gFallos) { gFallos--; return; }          // termino mal: no hizo nada
    uint32_t *d = (uint32_t *)(uintptr_t)gOp.dir;
    if (gOp.borra) memset(d, 0xFF, 4096); else for (uint32_t i = 0; i < gOp.n; i++) d[i] &= gOp.p[i];   // lee el origen al FINAL
  }
}
uint32_t millis() { return gMs; }
void delay(uint32_t ms) { avanza(ms); }
void tocaRegistro(uint32_t e) { if (gSd) gReinicios++; else if (e) memset((void *)(uintptr_t)e, 0xFF, 4096); }
uint32_t sd_softdevice_is_enabled(uint8_t *e) { *e = gSd; return 0; }
static uint32_t pide(bool b, uint32_t d, const uint32_t *p, uint32_t n) {
  if (gOp.hay) return NRF_ERROR_BUSY;
  gOps++; gOp = {true, b, d, p, n}; gFinMs = gMs + (b ? 90 : 12); return 0;
}
uint32_t sd_flash_page_erase(uint32_t pag) { return pide(true, pag * 4096, nullptr, 0); }
uint32_t sd_flash_write(uint32_t *d, const uint32_t *p, uint32_t n) { return pide(false, (uint32_t)(uintptr_t)d, p, n); }
static int mal; static void ok(const char *q, bool c) { printf("%s %s\n", c ? "ok" : "NO", q); if (!c) mal++; }
int main() {
  uint8_t *f = (uint8_t *)VirtualAlloc((void *)0x20000000, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
  if (!f) return 9;
  memset(f, 0xFF, 0x10000);
  static uint32_t pag[1024]; for (int i = 0; i < 1024; i++) pag[i] = 0x01010101u * (i & 255) ^ (i << 13);
  for (int v = 0; v < 2; v++) {
    gSd = v; const char *q = v ? "SD" : "registro"; char t[90]; const uint32_t D = 0x20000000u + v * 0x4000;
#define OK(txt, c) do { snprintf(t, sizeof t, "%s: %s", q, txt); ok(t, c); } while (0)
    OK("borra y escribe una pagina entera", nvmBorra(D) && nvmEscribe(D, pag, 1024) && !memcmp(f + v * 0x4000, pag, 4096));
    OK("borra lo escrito", nvmBorra(D) && ((uint32_t *)(uintptr_t)D)[1023] == 0xFFFFFFFFu);
    char s[] = "x12345678901234567890123456789012345678901234567890123456789012345678901";
    OK("bytes sueltos, origen sin alinear", nvmEscribeBytes(D, s + 1, 71) && !memcmp((void *)(uintptr_t)D, s + 1, 71) && ((uint8_t *)(uintptr_t)D)[71] == 0xFF);
    uint32_t a = 0x0001FFFFu, b = 0x00010023u;
    if (v) { OK("segunda vez en el mismo sitio: solo baja bits", nvmEscribe(D + 256, &a, 1) && nvmEscribe(D + 256, &b, 1) && *(uint32_t *)(uintptr_t)(D + 256) == b); }
  }
  ok("con el Bluetooth arriba NO se toca ni un registro", gReinicios == 0);
  uint32_t w = 5; pide(true, 0x20008000u, nullptr, 0);
  ok("si el Bluetooth esta grabando lo suyo, espera", nvmEscribe(0x20005000u, &w, 1) && *(uint32_t *)0x20005000 == 5);
  gFallos = 1; nvmEscribeBytes(0x20006000u, &w, 4); ok("si una sale mal, repite", *(uint32_t *)0x20006000 == 5);
  gMudo = true; uint32_t t0 = gMs; ok("si no contesta nunca, se rinde", !nvmEscribe(0x20007000u, &w, 1) && gMs - t0 < 4000);
  return mal;
}
