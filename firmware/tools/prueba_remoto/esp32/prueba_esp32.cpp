// placa_esp32.cpp y nvm_esp32.cpp de verdad (placa LoRa32), con el chip fingido.
#include <Arduino.h>
#include "esp32_falso.h"
#include "../../../src/placa_esp32.cpp"
#include "../../../src/nvm.h"
uint32_t gReloj = 0; int leePin(uint32_t) { return 1; }
esp_sleep_wakeup_cause_t gCausa = ESP_SLEEP_WAKEUP_UNDEFINED; uint64_t gDormirUs; bool gBotonDespierta; float gPinMv; TwoWire Wire;
esp_partition_t gPartFalsa{0x22000}; uint8_t gNor[0x22000]; bool gHayPart = true;
void esp_restart() { throw Duerme(); }
static int mal; static void ok(const char *q, bool c) { printf("%s %s\n", c ? "ok" : "NO", q); if (!c) mal++; }
template <class F> static bool duerme_(F f) { try { f(); } catch (Duerme &) { return true; } return false; }
static void bat(float mv) { gPinMv = mv / 2; }
int main() {
  bat(3100); ok("arranque normal con bateria baja: arranca y no anuncia vuelta", !placaArranca());
  ok("bateria medida con su divisor", fabsf(placaBateriaMv() - 3100) < 3);
  ok("con bateria no se da por enchufada", !placaConCorriente());
  bat(300); ok("sin bateria puesta: no se duerme", placaConCorriente());
  bat(3200); ok("se duerme 15 min", duerme_([] { placaDuermeBateria(3600); }) && gDormirUs == 900000000ULL);
  gCausa = ESP_SLEEP_WAKEUP_TIMER; bat(3500);
  ok("despierta por reloj y aun no llega: otra vez a dormir 15 min", duerme_([] { placaArranca(); }) && gDormirUs == 900000000ULL);
  ok("y otra", duerme_([] { placaArranca(); }));
  bat(3650); bool vuelve = false; ok("ya ha cargado: arranca y anuncia que ha vuelto", !duerme_([&] { vuelve = placaArranca(); }) && vuelve);
  ok("solo lo anuncia una vez", !placaArranca());
  ok("tormenta: duerme lo pedido, sin marcarlo como bateria baja", duerme_([] { placaDuermeSegundos(3600); }) && gDormirUs == 3600000000ULL);
  bat(3500); ok("al volver de la tormenta arranca aunque no llegue a 3,6 V", !duerme_([] { placaArranca(); }));
  ok("apagado a mano: sin nada que lo despierte", duerme_([] { placaApaga(); }) && gDormirUs == 0 && !gBotonDespierta);
  memset(gNor, 0, sizeof gNor);
  uint32_t w[3] = {0x11223344, 0xAABBCCDD, 5};
  ok("borra y escribe la pagina de configuracion", nvmBorra(0xE8000) && nvmEscribe(0xE8000, w, 3) && !memcmp(nvmPtr(0xE8000), w, 12));
  ok("borra solo su pagina", gNor[0x1FFFF] == 0 && gNor[0x21000] == 0 && gNor[0x20FFF] == 0xFF);
  ok("bytes sueltos", nvmEscribeBytes(0xE8010, "hola!", 5) && !memcmp(nvmPtr(0xE8010), "hola!", 5));
  ok("la ultima pagina cabe y la siguiente no existe", nvmBorra(0xE9000) && !nvmBorra(0xEA000) && !nvmBorra(0xC7000));
  ok("no escribe a caballo del final", !nvmEscribeBytes(0xE9FFE, "abcd", 4));
  return mal;
}
