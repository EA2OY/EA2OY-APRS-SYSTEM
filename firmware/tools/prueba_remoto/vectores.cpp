// La criptografia contra los ejemplos publicados en las normas, y el "*" de los paquetes KISS.
#include <initializer_list>
#include <stdio.h>
#include <string.h>
#include "ax25.h"
#include "remoto_nucleo.h"
static void mira(const char *que, const uint8_t *h, const char *esp) {
  char s[65]; for (int i = 0; i < 32; i++) snprintf(s + 2 * i, 3, "%02x", h[i]);
  printf("%s %s\n", strcmp(s, esp) ? "NO" : "ok", que);
}
#define U(x) ((const uint8_t *)(x))
int main() {
  uint8_t h[32], k[131], d[1000];
  remSha256(U("abc"), 3, h); mira("SHA-256 \"abc\"", h, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  remSha256(U(""), 0, h); mira("SHA-256 vacio", h, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
  const char *l = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  remSha256(U(l), 56, h); mira("SHA-256 56 bytes", h, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
  memset(k, 0x0b, 20); remHmac(k, 20, U("Hi There"), 8, h); mira("HMAC RFC 4231 caso 1", h, "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
  remHmac(U("Jefe"), 4, U("what do ya want for nothing?"), 28, h); mira("HMAC RFC 4231 caso 2", h, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
  memset(k, 0xaa, 131); memset(d, 0xdd, 50); remHmac(k, 20, d, 50, h); mira("HMAC RFC 4231 caso 3", h, "773ea91e36800e46854db8ebd09181a72959098b3ef8c122d9635514ced565fe");
  const char *g = "Test Using Larger Than Block-Size Key - Hash Key First";
  remHmac(k, 131, U(g), strlen(g), h); mira("HMAC RFC 4231 caso 6", h, "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54");
  char b[40]; remBase32(U("fooba"), 5, b); printf("%s base32 \"fooba\"\n", strcmp(b, "MZXW6YTB") ? "NO" : "ok");
  for (const char *via : {"WIDE1-1", "EA1Z*,WIDE2-1", "EA1Z,WIDE1*", "EA1Z,EA2ZZ-3*,WIDE2-1"}) {
    uint8_t f[300]; char lin[300], esp[300];
    const int m = ax25Build("EA2OY", 7, "APRS", 0, via, U("hola"), 4, f, sizeof(f));
    const int r = m > 0 ? ax25ToTextLine(f, (size_t)m, lin, sizeof(lin)) : m;
    snprintf(esp, sizeof(esp), "EA2OY-7>APRS,%s:hola", via);
    printf("%s KISS ida y vuelta: %s\n", r < 0 || strcmp(lin, esp) ? "NO" : "ok", via);
  }
}
