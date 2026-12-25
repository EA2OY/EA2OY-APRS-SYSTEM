# -*- coding: utf-8 -*-
"""Compila para el PC el nodo con WiFi de mentira y la pagina de verdad (ver web/nodo_web.cpp)."""
import concurrent.futures as cf, glob, os, runpy, subprocess, sys
AQUI = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/'); RAIZ = os.path.dirname(os.path.dirname(AQUI)); SRC = RAIZ + '/src/'
def compila(zig, obra, puerto=8077, minuto=1000):
    """minuto: cuantos ms dura un minuto en las esperas de la red propia. Devuelve el programa."""
    O = os.path.join(obra, 'prueba_web_%d_%d' % (puerto, minuto)); os.makedirs(O, exist_ok=True)
    os.environ.setdefault('ZIG_GLOBAL_CACHE_DIR', os.path.join(O, 'zc')); os.environ.setdefault('ZIG_LOCAL_CACHE_DIR', os.path.join(O, 'zl'))
    runpy.run_path(RAIZ + '/extra_scripts/web_incrustada.py')['prepara'](RAIZ + '/web/index.html', O + '/pagina')
    J = glob.glob(RAIZ + '/.pio/libdeps/*/ArduinoJson/src')[0]
    FL = ['-std=gnu++17', '-Wall', '-Wno-int-to-pointer-cast', '-Wno-unused-function', '-Wno-unused-variable', '-Wno-deprecated-declarations', '-Wno-macro-redefined', '-Wno-unused-value',
          '-DWIN32_LEAN_AND_MEAN', '-DNOMINMAX', '-D_CRT_SECURE_NO_WARNINGS', '-DFAKETEC_BOARD_FAKETEC', '-DFAKETEC_RADIO_SX1262', '-DHAS_OLED=1', '-DBLE_FUERA=1', '-DCON_IGATE=1', '-DCON_WEB=1', '-DLINEA_BLE_LARGA=1',
          '-DAPP_VERSION_STR="t"', '-DAPP_BUILD_NUM="b0"', '-DARDUINOJSON_ENABLE_ARDUINO_STRING=1', '-DIG_SEG=50u', '-DWEB_MIN=%du' % minuto, '-DWEB_PUERTO=%d' % puerto, '-DWEB_PUERTO_DNS=%d' % (puerto + 1),
          '-DWEB_RED_PROPIA=0x7F000000u', '-DWEB_NOMBRE_PROPIO="127.0.0.1:%d"' % puerto] + ['-I' + x for x in (AQUI, AQUI + '/web', AQUI + '/igate', SRC, J, O + '/pagina')]
    fs = [SRC + n + '.cpp' for n in 'remoto_nucleo remoto ax25 config nvm store lastpos flog aprs cli igate igate_nucleo igate_red protocol usb_lector web_nodo web_servidor'.split()] + [AQUI + '/web/nodo_web.cpp']
    cab = max(map(os.path.getmtime, glob.glob(SRC + '*.h') + glob.glob(AQUI + '/*.h') + glob.glob(AQUI + '/nodo.cpp') + glob.glob(AQUI + '/igate/*.h') + glob.glob(AQUI + '/web/**/*.h', recursive=True) + [O + '/pagina/pagina_web_datos.h']))
    def obj(f):
        o = os.path.join(O, os.path.basename(f)[:-4] + '.o')
        if os.path.exists(o) and os.path.getmtime(o) > max(cab, os.path.getmtime(f)): return o, 0, ''
        ex = [] if f.endswith('nodo_web.cpp') else ['-include', AQUI + '/igate/reloj_real.h']
        r = subprocess.run([zig, 'c++', '-c'] + FL + ex + [f, '-o', o], capture_output=True, text=True, encoding='utf-8', errors='replace')
        return o, r.returncode, r.stderr
    with cf.ThreadPoolExecutor(min(6, os.cpu_count() or 4)) as ex: rs = list(ex.map(obj, fs))
    for o, c, e in rs:
        if e.strip(): print(e[:3000])
    if any(c for _, c, _ in rs): sys.exit('no compila')
    exe = os.path.join(O, 'nodo_web.exe')
    subprocess.run([zig, 'c++'] + [o for o, _, _ in rs] + ['-o', exe, '-lws2_32'], check=True)
    return exe
if __name__ == '__main__': print(compila(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 8077, int(sys.argv[4]) if len(sys.argv) > 4 else 60000))
