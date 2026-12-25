// radio.cpp de verdad contra un chip de mentira.
#include <RadioLib.h>
#include "radio.h"
#include "pins_board.h"
uint32_t gReloj = 1000; Stream Serial; FNvmc gNvmc; FRng gRng; FPower gPower; FWdt gWdt; Chip gChip; SPIClass SPI; int gDbm = 0;
#ifdef PLACA_ESP32
void esp_restart() { exit(9); }
#endif
int leePin(uint32_t) { gReloj++; return gChip.dio1; }
void buttonNoteRadioTx(uint32_t, uint32_t) {} bool tncActive() { return false; }
// El SX1262 se intenta con y sin TCXO; el SX1278 solo tiene una forma de arrancar.
#ifdef RADIO_SX1278
static const int kIntentos = 1;
#else
static const int kIntentos = 2;
#endif
static int n, mal; static std::string visto;
static float senal;
static void cb(const uint8_t *d, size_t l, float r, float) { n++; senal = r; visto.assign((const char *)d, l); }
static void ok(const char *q, bool c) { printf("%s %s\n", c ? "ok" : "NO", q); if (!c) mal++; }
int main() {
  DigiConfig c; c.frequencyHz = 433775000; c.spreadingFactor = 12; c.signalBandwidthKhz = 125; c.codingRate4 = 5; c.powerDbm = 22;
  radioSetRxCallback(cb); ok("arranca", radioSetup(c));
  gChip.llega("uno"); radioLoop(); ok("recibe", n == 1 && visto == "uno"); ok("la senal es la recibida, no la estimada tras el filtro", senal == -110.0f && radioLastRssi() == -110.0f);
  radioScanChannel(); radioRestartRx(); for (int i = 0; i < 5; i++) radioLoop(); ok("la escucha del canal no se toma por un paquete", n == 1);
  radioScanChannel(); radioSendFrame((const uint8_t *)"x", 1); radioLoop(); ok("transmitir tampoco", n == 1 && gChip.txs == 1);
  gChip.llega("dos"); radioScanChannel(); radioSendFrame((const uint8_t *)"x", 1); radioLoop(); radioLoop(); ok("paquete recibido justo antes de escuchar: se entrega, una vez y entero", n == 2 && visto == "dos");
  gChip.llega("tres"); radioSendFrame((const uint8_t *)"x", 1); radioLoop(); ok("lo mismo justo antes de transmitir", n == 3 && visto == "tres");
  gChip.ocupado = true; ok("canal ocupado", radioScanChannel() == RADIOLIB_LORA_DETECTED); gChip.llega("cuatro"); radioLoop(); ok("y mientras espera sigue escuchando", n == 4 && visto == "cuatro"); gChip.ocupado = false;
  gChip.sinFin = true; uint32_t t = gReloj; int16_t r = radioScanChannel(); ok("la radio no contesta a la escucha: sale sola en menos de 2 s", r < 0 && r != RADIOLIB_CHANNEL_FREE && gReloj - t < 2000); gChip.sinFin = false;
  c.frequencyHz = 433900000; c.spreadingFactor = 10; radioApplyModem(c); ok("cambia de frecuencia y SF", gChip.mhz > 433.89f && gChip.sf == 10); gChip.llega("cinco"); radioLoop(); ok("y recibe alli", visto == "cinco");
  { c.spreadingFactor = 12; radioApplyModem(c); gChip.cortes = 0;
    gChip.irq = 0x14; gReloj += 61000; for (int i = 0; i < 20; i++) { gReloj += 100; radioLoop(); }
    ok("con un paquete entrando no se reinicia la ganancia", gChip.cortes == 0 && gChip.rx);
    ok("ni se escucha el canal: cuenta como ocupado", radioScanChannel() == RADIOLIB_LORA_DETECTED && gChip.cortes == 0);
    gChip.llega("largo"); radioLoop(); ok("y el paquete llega entero", visto == "largo"); radioLoop();
    gChip.irq = 0x04; uint32_t t0 = gReloj; radioEsperaRecepcion(10000); ok("un preambulo falso no calla al nodo ni 2 s", gReloj - t0 < 2000 && !radioRecibiendo());
    gChip.irq = 0x14; t0 = gReloj; radioEsperaRecepcion(60000); ok("una cabecera atascada, menos de 16 s", gReloj - t0 < 16000 && !radioRecibiendo());
    gReloj += 100000; gChip.irq = 0x04; ok("y el siguiente preambulo se vuelve a respetar", radioRecibiendo()); gChip.irq = 0; radioRestartRx(); }
  gChip.muerto = true; for (int i = 0; i < 3; i++) radioSendFrame((const uint8_t *)"x", 1); int b = gChip.begins; gReloj += 61000; radioLoop(); ok("tres fallos: reintenta arrancar", gChip.begins == b + kIntentos && !radioReady());
  b = gChip.begins; gReloj += 61000; radioLoop(); ok("sin prisa: la espera se dobla", gChip.begins == b);
  gChip.muerto = false; gReloj += 120000; radioLoop(); ok("vuelve sola, en la frecuencia que tenia", radioReady() && gChip.mhz > 433.89f); gChip.llega("seis"); radioLoop(); ok("y recibe", visto == "seis");
  #ifdef RADIO_SX1278
  ok("22 dBm pedidos: pone sus 20", gDbm == 20); radioApplyPower(18); ok("18 no existe: pone 17", gDbm == 17 && radioPowerDbm() == 17);
  gChip.llega("siete"); radioLoop(); ok("cambiar la potencia no lo deja sordo", visto == "siete");
#endif
  radioShutdown(); b = gChip.begins; gReloj += 9000000; radioLoop(); ok("apagada a proposito: no se enciende sola", gChip.begins == b);
  return mal;
}
