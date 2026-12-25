// pagina_web.cpp — ver pagina_web.h
// License: GPL-3.0
#include "pins_board.h"
#ifdef CON_IGATE
#include "pagina_web.h"

__asm__(
    ".section .rodata.pagina_web,\"a\"\n"
    ".global pagina_web_ini\n.global pagina_web_fin\n.balign 4\n"
    "pagina_web_ini:\n.incbin \"" PAGINA_WEB_FICHERO "\"\n"
    "pagina_web_fin:\n.byte 0\n.balign 4\n.previous\n");
extern "C" const uint8_t pagina_web_ini[], pagina_web_fin[];

const uint8_t *paginaWeb(size_t &n) {
  n = (size_t)(pagina_web_fin - pagina_web_ini);
  return pagina_web_ini;
}
#endif
