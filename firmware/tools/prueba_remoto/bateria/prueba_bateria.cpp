// bateria.h contra un ADC de mentira que, como el de verdad, se queda corto si se le da poco
// tiempo con un divisor de 2 x 1 MOhm.
#include <Arduino.h>
static int gBits = 10, gUs = 3; static float gPinMv = 0;
void analogReadResolution(int b) { gBits = b; }
void analogSampleTime(uint8_t us) { gUs = us; }
uint32_t analogRead(uint32_t) {
  return (uint32_t)(gPinMv * (gUs >= 40 ? 1.0f : 0.95f) / 3000.0f * ((1 << gBits) - 1) + 0.5f);
}
#include "bateria.h"
static int mal; static void ok(const char *q, bool c) { printf("%s %s\n", c ? "ok" : "NO", q); if (!c) mal++; }
int main() {
  gPinMv = 1885;  // 3,77 V en la bateria
  const float mv = bateriaLeeMv(4, 2.0f);
#if defined(FAKETEC_BOARD_TECHO)
  ok("lee 3,77 V", fabsf(mv - 3770) < 5);
#else
  ok("lee como siempre (3 us, 10 bits)", fabsf(mv - 3770 * 0.95f) < 8);
#endif
  ok("deja el ADC como estaba", gBits == 10 && gUs == 3);
  for (int corte : {3200, 3400, 3500}) {
    bool sube = true; int antes = 0;
    for (int m = 2500; m <= 4400; m++) { int p = bateriaPorcentaje(m / 1000.0f, corte); if (p < antes || p > 100) sube = false; antes = p; }
    ok("nunca baja al subir la tension", sube);
    ok("0 en el corte y 100 llena", bateriaPorcentaje(corte / 1000.0f, corte) == 0 && bateriaPorcentaje(4.2f, corte) == 100);
  }
  ok("3,80 V con corte a 3,2: cerca de la mitad", abs(bateriaPorcentaje(3.80f, 3200) - 59) <= 1);
  ok("cortes raros (2500 y 4200) no rompen", bateriaPorcentaje(3.0f, 2500) == 0 && bateriaPorcentaje(4.15f, 4200) == 0 && bateriaPorcentaje(4.3f, 4200) == 100);
  return mal;
}
