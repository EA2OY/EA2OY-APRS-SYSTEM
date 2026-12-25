// pagina_web.h — web/index.html comprimida, dentro del programa (extra_scripts/web_incrustada.py).
// License: GPL-3.0
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "pagina_web_datos.h"   // generada: PAGINA_WEB_MARCA y PAGINA_WEB_FICHERO

const uint8_t *paginaWeb(size_t &n);
