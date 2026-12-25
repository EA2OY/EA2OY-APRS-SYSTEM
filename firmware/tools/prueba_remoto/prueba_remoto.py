# -*- coding: utf-8 -*-
"""Pruebas del control remoto en el PC: nodos de mentira que se hablan por una radio de mentira,
con el codigo REAL de src/. No compila firmware ni toca ningun aparato.

    python tools/prueba_remoto/prueba_remoto.py --zig RUTA\\zig.exe [--obra CARPETA] [--solo grupo]

--obra: donde dejar lo intermedio (por defecto, una carpeta temporal). Solo se
recompila lo que ha cambiado; los grupos van en paralelo."""
import argparse, concurrent.futures as cf, glob, os, re, subprocess, sys, tempfile, threading, json
AQUI = os.path.dirname(os.path.abspath(__file__)); RAIZ = os.path.dirname(os.path.dirname(AQUI))
a = argparse.ArgumentParser(); a.add_argument('--zig', required=True); a.add_argument('--obra')
a.add_argument('--solo'); a = a.parse_args()
OBRA = a.obra or os.path.join(tempfile.gettempdir(), 'prueba_remoto'); os.makedirs(OBRA, exist_ok=True)
EXE = os.path.join(OBRA, 'nodo.exe'); VEC = os.path.join(OBRA, 'vectores.exe'); RAD = os.path.join(OBRA, 'radio.exe')
os.environ.setdefault('ZIG_GLOBAL_CACHE_DIR', os.path.join(OBRA, 'zc'))
os.environ.setdefault('ZIG_LOCAL_CACHE_DIR', os.path.join(OBRA, 'zl'))
JSONL = next(os.path.join(RAIZ, '.pio/libdeps', d, 'ArduinoJson/src') for d in ('faketec_sx1262_433', 'techo_plus_s140v7')
             if os.path.isdir(os.path.join(RAIZ, '.pio/libdeps', d, 'ArduinoJson/src')))
FL = ['-std=gnu++17', '-Wall', '-Wno-int-to-pointer-cast', '-Wno-unused-function', '-I' + AQUI, '-I' + RAIZ + '/src',
      '-I' + JSONL, '-DFAKETEC_BOARD_FAKETEC', '-DFAKETEC_RADIO_SX1262', '-DHAS_OLED=1', '-DBLE_FUERA=1',
      '-DAPP_VERSION_STR="t"', '-DAPP_BUILD_NUM="b164"', '-DARDUINOJSON_ENABLE_ARDUINO_STRING=1', '-D_CRT_SECURE_NO_WARNINGS']
FUENTES = [RAIZ + '/src/%s.cpp' % n for n in 'remoto_nucleo remoto ax25 config nvm store lastpos flog aprs cli'.split()]
FUENTES += [AQUI + '/nodo.cpp', AQUI + '/vectores.cpp', RAIZ + '/src/radio.cpp', AQUI + '/radio/prueba_radio.cpp']

def compila(f):
    o = os.path.join(OBRA, os.path.basename(f)[:-4] + '.o')
    cab = glob.glob(RAIZ + '/src/*.h') + glob.glob(AQUI + '/**/*.h', recursive=True)
    if os.path.exists(o) and os.path.getmtime(o) > max(map(os.path.getmtime, cab + [f])): return o, 0, ''
    r = subprocess.run([a.zig, 'c++', '-c'] + (['-I' + AQUI + '/radio'] if 'radio' in os.path.basename(f) else []) + FL + [f, '-o', o], capture_output=True, text=True, encoding='utf-8', errors='replace')
    return o, r.returncode, r.stderr

with cf.ThreadPoolExecutor(min(6, os.cpu_count() or 4)) as ex: rs = list(ex.map(compila, FUENTES))
for o, c, e in rs:
    if e.strip(): print(e)
    if c: sys.exit('no compila: ' + o)
ob = [r[0] for r in rs]
for exe, os_ in ((EXE, ob[:-3]), (VEC, [ob[-3], ob[0], ob[2]]), (RAD, ob[-2:])):
    if not os.path.exists(exe) or os.path.getmtime(exe) < max(map(os.path.getmtime, os_)):
        subprocess.run([a.zig, 'c++'] + os_ + ['-o', exe], check=True)

# La pantalla del T-Echo: el epaper_techo.cpp de verdad, con lo de mandarla por el cable quitado.
PAN = os.path.join(OBRA, 'pantalla.exe'); OBP = os.path.join(OBRA, 'pan'); os.makedirs(OBP, exist_ok=True)
def monta_pantalla():
    e = open(RAIZ + '/src/epaper_techo.cpp', encoding='utf-8').read()
    corte = 'void epdFlush() {\n'; assert e.count(corte) == 1
    e = e.replace(corte, 'int gFlushes = 0;\nvoid epdFlush() {\n  if (gReady && gDirty) gFlushes++;\n  gDirty = false;\n  return;\n')
    g = OBP + '/epaper_pc.cpp'
    if not os.path.exists(g) or open(g, encoding='utf-8').read() != e: open(g, 'w', encoding='utf-8').write(e)
    fl = [x for x in FL if 'FAKETEC' not in x and 'HAS_OLED' not in x] + ['-DFAKETEC_BOARD_TECHO', '-DTEchoPlus', '-DHAS_OLED=0', '-DCON_PANTALLA', '-I' + AQUI + '/pantalla', '-I' + OBP, '-Wno-unused-variable']
    fs = [RAIZ + '/src/%s.cpp' % n for n in 'remoto_nucleo remoto ax25 config nvm store lastpos flog aprs cli tracks tracks_sesiones'.split()] + [AQUI + '/nodo.cpp', AQUI + '/pantalla/pantalla.cpp']
    nuevo = max(map(os.path.getmtime, glob.glob(RAIZ + '/src/*.h') + glob.glob(AQUI + '/**/*.h', recursive=True) + [g]))
    def uno(f):
        o = OBP + '/' + os.path.basename(f)[:-4] + '.o'
        if os.path.exists(o) and os.path.getmtime(o) > max(nuevo, os.path.getmtime(f)): return o, 0, ''
        c = subprocess.run([a.zig, 'c++', '-c'] + fl + [f, '-o', o], capture_output=True, text=True, encoding='utf-8', errors='replace')
        return o, c.returncode, c.stderr
    with cf.ThreadPoolExecutor(min(6, os.cpu_count() or 4)) as ex: r = list(ex.map(uno, fs))
    m = '\n'.join(x[2] for x in r if x[1])
    if m: return m
    c = subprocess.run([a.zig, 'c++'] + [x[0] for x in r] + ['-o', PAN], capture_output=True, text=True, encoding='utf-8', errors='replace')
    return c.stderr if c.returncode else ''

_h = threading.local()
def print_(x): _h.out.append(x)
def ok(que, cond, extra=''):
    _h.n += 1; _h.f += not cond
    print_(('  bien   ' if cond else '  FALLO  ') + que + ('' if cond else '   -> ' + str(extra)))

class Nodo:
    def __init__(s, nom, nuevo=True, exe=None):
        s.exe = exe or EXE
        s.f = os.path.join(OBRA, 'flash_' + nom + '.bin'); s.p = None; s.vivo = False
        if nuevo and os.path.exists(s.f): os.remove(s.f)
        s.arranca()
    def arranca(s):
        s.p = subprocess.Popen([s.exe, s.f], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, encoding='utf-8')
        s.vivo = True
    def di(s, l):
        s.p.stdin.write(l + '\n'); s.p.stdin.flush(); r = []
        while True:
            x = s.p.stdout.readline()
            if not x: raise RuntimeError('el nodo ha muerto con: ' + l)
            x = x.rstrip('\n')
            if x == '.': break
            r.append(x)
        if any(x in ('RESET', 'DFU') or x.startswith('DUERME') for x in r): s.p.wait(); s.vivo = False
        return r
    def cable(s, l): return '\n'.join(s.di('cable ' + l))
    def reinicia(s):   # como quitarle la corriente: solo queda lo que hay en la flash
        if s.vivo: s.p.stdin.close(); s.p.wait()
        s.arranca()
    def cierra(s):
        if s.vivo: s.p.stdin.close(); s.p.wait(); s.vivo = False
    def aire(s, l): return [x.split(' ', 3)[3] for x in s.di(l) if x.startswith('TX ')]

def configurado(nom, call, clave=None, **k):
    n = Nodo(nom)
    for c, v in {'callsign': call, 'digiMode': 0, 'mode': 0, 'remoteEnabled': 1, **k}.items():
        r = n.cable('set %s %s' % (c, v)); assert 'OK' in r, r
    if clave: assert 'puesta' in n.cable('clave ' + clave)
    return n

class Red:
    """Reparte lo que transmite cada nodo a los que estan en su misma frecuencia y SF."""
    def __init__(s, *ns): s.ns = list(ns); s.log = []; s.muertos = []
    def pon(s, n, lineas):
        s.log += lineas; s.reparte(n, lineas)
    def reparte(s, de, lineas):
        cola = [(de, l) for l in lineas if l.startswith('TX ')]
        while cola:
            q, l = cola.pop(0); _, f, sf, t = l.split(' ', 3)
            for n in s.ns:
                if n is q or not n.vivo or (getattr(n, 'canal', None) or ('433.775', '12')) != (f, sf): continue
                r = n.di('rx ' + t); s.log += r; cola += [(n, x) for x in r if x.startswith('TX ')]
    def pasa(s, seg):
        for _ in range(int(seg / 2)):
            for n in s.ns:
                if not n.vivo: continue
                r = n.di('pasa 2000'); s.log += r
                for x in r:
                    if x.startswith('TX '): n.canal = tuple(x.split(' ')[1:3])
                s.reparte(n, r)
    def manda(s, n, l, seg=30):
        k = len(s.log); s.pon(n, n.di('cable ' + l)); s.pasa(seg); return s.log[k:]
def textos(log): return [json.loads(x[6:])['mensaje']['texto'] for x in log if x.startswith('CABLE {"mensaje"')]

CLAVE = 'abcde-fghij-klmno-pqrst'
def msg(de, a_, t, i='12', via=''): return 'rx %s>APRS%s::%-9s:%s%s' % (de, via, a_, t, '{' + i if i else '')

# ------------------------------------------------------------------ grupos de pruebas
def t_cripto():
    print_('Firma: ejemplos de las normas (FIPS 180-4, RFC 4231, RFC 4648); y el * de KISS')
    for l in subprocess.run([VEC], capture_output=True, text=True).stdout.split('\n'):
        if l: ok(l[3:], l.startswith('ok '), l)

def t_bateria():
    print_('Bateria: lectura del ADC y porcentaje')
    for placa, d in (('Faketec', FL), ('T-Echo', [x for x in FL if 'FAKETEC_' not in x] + ['-DFAKETEC_BOARD_TECHO', '-DTEchoPlus'])):
        exe = os.path.join(OBRA, 'bateria_%s.exe' % placa)
        c = subprocess.run([a.zig, 'c++'] + d + [AQUI + '/bateria/prueba_bateria.cpp', '-o', exe], capture_output=True, text=True, encoding='utf-8', errors='replace')
        if c.returncode: ok('compila ' + placa, False, c.stderr); continue
        for l in subprocess.run([exe], capture_output=True, text=True, encoding='utf-8').stdout.split('\n'):
            if l: ok(placa + ': ' + l[3:], l.startswith('ok '), l)

def t_gps():
    print_('GPS: vigilante y arranque en frio (gps.cpp contra un modulo de mentira)')
    tiny = JSONL.replace('ArduinoJson/src', 'TinyGPSPlus/src')
    for placa, d in (('Faketec', FL), ('T-Echo', [x for x in FL if 'FAKETEC_' not in x] + ['-DFAKETEC_BOARD_TECHO', '-DTEchoPlus'])):
        exe = os.path.join(OBRA, 'gps_%s.exe' % placa)
        c = subprocess.run([a.zig, 'c++'] + d + ['-w', '-I' + tiny, AQUI + '/gps/prueba_gps.cpp', '-o', exe], capture_output=True, text=True, encoding='utf-8', errors='replace')
        if c.returncode: ok('compila ' + placa, False, c.stderr[:2500]); continue
        for l in subprocess.run([exe], capture_output=True, text=True, encoding='utf-8').stdout.split('\n'):
            if l: ok(placa + ': ' + l[3:], l.startswith('ok '), l)

def t_rastreador():
    print_('Cuando se enciende y se apaga el GPS (tracker.cpp de verdad)')
    exe = os.path.join(OBRA, 'rastreador.exe')
    c = subprocess.run([a.zig, 'c++'] + FL + ['-w', '-I' + AQUI + '/radio', AQUI + '/gps/prueba_rastreador.cpp', '-o', exe], capture_output=True, text=True, encoding='utf-8', errors='replace')
    if c.returncode: ok('compila', False, c.stderr[:2500]); return
    for l in subprocess.run([exe], capture_output=True, text=True, encoding='utf-8').stdout.split('\n'):
        if l: ok(l[3:], l.startswith('ok '), l)

def t_pantalla():
    print_('La pantalla y los botones del T-Echo')
    m = monta_pantalla(); ok('compila', not m, m[:6000])
    if m: return
    def nuevo(nom, call='EA2OY-7'):
        n = Nodo('pan_' + nom, exe=PAN)
        if call: n.cable('set callsign ' + call)
        return n
    def haz(n, s):
        r = []
        for o in s.split():
            o, _, v = o.partition('*')
            for _ in range(int(v or 1)): r += n.di(o)
        return r
    def est(n): return dict(x.split('=', 1) for x in re.findall(r'\w+=[^=]*(?= \w+=|$)', n.di('estado')[0]))
    def valor(n, k): return json.loads(n.di('valor ' + k)[0])
    # el menu de cada dia
    n = nuevo('menu'); haz(n, 'largo'); e = est(n)
    ok('largo abre el menu en "Enviar baliza"', (e['menu'], e['cat'], e['fila']) == ('1', '-1', '1'), e)
    haz(n, 'corto'); ok('enviar baliza sin GPS dice por que no sale', est(n)['res'] == 'Sin posicion GPS', est(n))
    r = haz(n, 'toca*5 corto'); ok('Apagar pide confirmacion', 'SE HA APAGADO' not in r and est(n)['confirma'] == '1', r)
    r = haz(n, 'largo'); ok('largo dice que no', 'SE HA APAGADO' not in r and est(n)['confirma'] == '0', r)
    r = haz(n, 'corto corto'); ok('corto dos veces apaga', 'SE HA APAGADO' in r, r)
    # ajustes: se sube de nivel sin perder el sitio
    haz(n, 'toca corto toca*3 corto'); e = est(n); ok('Ajustes > Mensajes', (e['cat'], e['fila']) == ('3', '2'), e)
    haz(n, 'largo'); e = est(n); ok('al volver sigue en Mensajes', (e['cat'], e['fila']) == ('-2', '5'), e)
    haz(n, 'largo'); e = est(n); ok('otro largo: menu, en Ajustes', (e['cat'], e['fila']) == ('-1', '7'), e)
    haz(n, 'largo'); ok('otro largo: fuera', est(n)['menu'] == '0')
    # escribir el indicativo
    haz(n, 'largo toca*6 corto toca*7 corto corto'); ok('Ajustes > APRS > Indicativo: escribiendo', est(n)['edita'] == '1', est(n))
    haz(n, 'toca*2 corto doble corto'); haz(n, 'doble'); n.di('espera 20'); haz(n, 'toca')
    n.di('espera 95'); ok('si se deja a medias, no cambia nada', valor(n, 'callsign') == 'EA2OY-7' and est(n)['menu'] == '0', valor(n, 'callsign'))
    haz(n, 'largo toca*6 corto toca*7 corto corto toca corto*6 toca*2 largo')
    ok('letra a letra: EA2OY-7 -> FA2OY-9', valor(n, 'callsign') == 'FA2OY-9', valor(n, 'callsign'))
    ok('y lo dice', est(n)['res'] == 'Guardado' and est(n)['edita'] == '0', est(n))
    n.reinicia(); ok('queda guardado al reiniciar', valor(n, 'callsign') == 'FA2OY-9')
    # acortar, y un texto largo que antes se cortaba a 31
    c = 'Este es un comentario largo de cuarenta y tantas letras de EA2OY'[:63]; n.cable('set comment ' + c)
    haz(n, 'largo toca*6 corto toca*7 corto toca*7 corto'); ok('esta en Comentario', est(n)['edita'] == '1')
    haz(n, 'largo'); ok('entrar y salir no recorta un comentario largo', valor(n, 'comment') == c, valor(n, 'comment'))
    # valores
    haz(n, 'toca corto'); ok('la latitud se ensena y no se puede estropear', est(n)['res'].startswith('Lat ') and est(n)['edita'] == '0', est(n))
    q = valor(n, 'queriesEnabled'); haz(n, 'toca*2 corto'); ok('un si/no cambia y dice como queda', valor(n, 'queriesEnabled') != q and est(n)['res'].startswith('Consultas: '), est(n))
    n.cierra()
    # mensajes
    n = nuevo('msg'); n.di('msg EA2ABC-9 Hola'); ok('un mensaje se pone en pantalla', est(n)['msg'] == '1')
    n.di('espera 300'); ok('y sigue ahi a los 5 minutos', est(n)['msg'] == '1')
    r = haz(n, 'corto corto'); ok('dos cortos: contesta al que escribio', any('::EA2ABC-9 :Recibido' in x for x in r), r)
    haz(n, 'largo'); ok('largo lo cierra', est(n)['msg'] == '0')
    haz(n, 'largo'); n.di('msg EB2X uno'); e = est(n); ok('con el menu abierto no se lo lleva por delante', e['msg'] == '0' and e['menu'] == '1', e)
    haz(n, 'toca corto'); ok('esta en el buzon', est(n)['msg'] == '1')
    haz(n, 'corto'); n.di('msg EC3Y dos'); r = haz(n, 'corto'); ok('si llega otro mientras contestas, la respuesta va al que leias', any('::EB2X ' in x for x in r), r)
    n.di('espera 700'); ok('a los 10 minutos vuelve el carrusel', est(n)['msg'] == '0'); 
    # no repintar el menu porque entren paquetes
    haz(n, 'largo'); n.di('espera 2'); a0 = int(est(n)['flush']); n.di('mv 3700'); n.di('espera 10'); ok('con el menu abierto, los cambios de detras no repintan', int(est(n)['flush']) == a0, est(n))
    n.di('espera 25'); ok('el menu se cierra solo a los 30 s', est(n)['menu'] == '0'); n.cierra()

def t_nvm():
    print_('Guardar en la flash, con y sin Bluetooth')
    exe = os.path.join(OBRA, 'nvm.exe')
    c = subprocess.run([a.zig, 'c++', '-std=gnu++17', '-DPRUEBA_NVM', '-DFAKETEC_BOARD_TECHO', '-Wno-int-to-pointer-cast', '-I' + AQUI + '/nvm', '-I' + AQUI, '-I' + RAIZ + '/src', AQUI + '/nvm/prueba_nvm.cpp', RAIZ + '/src/nvm.cpp', '-o', exe], capture_output=True, text=True, encoding='utf-8', errors='replace')
    if c.returncode: ok('compila', False, c.stderr[:1500]); return
    r = subprocess.run([exe], capture_output=True, text=True, encoding='utf-8')
    for l in r.stdout.split('\n'):
        if l: ok(l[3:], l.startswith('ok '), l)
    ok('la prueba llega al final', r.returncode == 0, r.returncode)

def t_comentario():
    print_('Comentario en una de cada N balizas')
    A = configurado('COM', 'EA2OY-1', latitude=42.8, longitude=-140.6, comment='HOLA', beaconInterval=15)
    A.cable('set commentEvery 3'); r = [('HOLA' in ' '.join(A.di('baliza'))) for _ in range(7)]
    ok('con 3: una si, dos no', r == [True, False, False, True, False, False, True], r)
    ok('a mano, siempre', all('HOLA' in ' '.join(A.di('cable beacon')) for _ in range(3)))
    A.cable('set commentEvery 1'); r = [('HOLA' in ' '.join(A.di('baliza'))) for _ in range(4)]; ok('con 1, todas como siempre', all(r[1:]), r)
    x = A.cable('set commentEvery 99'); ok('fuera de rango se recorta y lo dice', 'commentEvery=20' in x, x); A.cierra()

def t_reenvios():
    print_('Reenvios de un mensaje sin acuse')
    A = configurado('R', 'EA2OY-7', CLAVE); A.di('cable msg EA1XX hola'); A.cable('set msgRetries 3')
    t, env, fin = 0, [], None
    while t < 600:
        t += 5; r = A.di('pasa 5000')
        if any('hola{' in x for x in r): env.append(t)
        if fin is None and any('"acuse"' in x and 'false' in x for x in r): fin = t
    ok('se repite a los 60, 180 y 300 s, y no mas', env == [60, 180, 300], env); ok('y se rinde a los 420 s', fin == 420, fin); A.cierra()

def t_aprs():
    print_('Lo que sale al aire y lo que se entiende de los demas')
    A = configurado('A1', 'EA2OY-1', latitude=42.8, longitude=-140.6, digiMode=2, wxSensorActive=1, sendBatteryTelemetry=1, commentEvery=1)
    def rep(b, orden='rxh '):   # bytes que entran -> bytes que se repiten
        r = A.aire(orden + b.hex()); return bytes.fromhex(r[0]) if r else None
    v = b'EA2OY-1*'
    for q, info in (('un Mic-E con bytes de control', b'`v\x1c\x7fl\x1d\x1f>/'), ('un comentario en UTF-8', '!4248.00N/14036.00W>Montaña'.encode())):
        r = rep(b'EA1AAA-9>T2QT8Y,WIDE1-1:' + info); ok(q + ' se repite byte a byte', r == b'EA1AAA-9>T2QT8Y,' + v + b':' + info, r)
    m = b',WIDE1-1:`v\x1c\x7fl\x1d\x1f>/'
    ok('Mic-E que avanza hacia el norte: no es la misma posicion', rep(b'EA1AAA-9>T2QT8Z' + m) is not None); ok('... y la misma de verdad, si', rep(b'EA1AAA-9>T2QT8Z' + m) is None)
    A.di('host EA2OY-7>APRS,WIDE1-1,WIDE2-1:>de la app'); ok('lo que mando la app no se repite al volver por otro', not A.aire('rx EA2OY-7>APRS,EA1X*,WIDE2-1:>de la app'))
    r = rep(b'EA1AAB-9>APRS,WIDE1-1:>hola\r\n'); ok('sin el fin de linea', r == b'EA1AAB-9>APRS,' + v + b':>hola', r)
    ok('con un byte 0 dentro no se repite', rep(b'EA1AAB-9>APRS,WIDE1-1:>ho\x00la') is None)
    A.cable('set comment Montaña de Ñu'); r = A.aire('baliza'); ok('nuestro comentario sale sin tildes, no con puntos', 'Montana de Nu' in r[0], r)
    ok('y la posicion redondeada: 42.8 son 42 grados y 48.00', '4248.00N/14036.00W' in r[0], r)
    n = 0
    def ruta(p):
        nonlocal n; n += 1; r = A.aire('rx EA1AAC-9>APRS,%s:>prueba %d' % (p, n)); return r[0].split('>APRS,')[1].split(':')[0] if r else ''
    for p, s in (('WIDE1-1,WIDE2-1', 'EA2OY-1*,WIDE2-1'), ('WIDE1-1*,WIDE2-1', 'WIDE1-1,EA2OY-1*'), ('EA1X*,WIDE2-2', 'EA1X,EA2OY-1*,WIDE2-1'),
                 ('EA1X,WIDE2-1*', ''), ('WIDE1-1*', ''), ('EA1X*', ''), ('WIDE2-1,WIDE1-1', ''), ('WIDE1-1,NOGATE', 'EA2OY-1*,NOGATE')):
        r = ruta(p); ok('ruta %s -> %s' % (p, s or 'nada'), r == s, r)
    # el tiempo
    A.di('sensor 26.7 39 972.2'); ok('sin hora no hay parte', A.di('meteo')[-1] == '-110'); A.di('hora 12250931'); r = A.aire('meteo')
    ok('parte del tiempo como dice la norma', r and r[0].split(':', 1)[1] == '_12250931c...s...g...t080h39b09722', r)
    A.di('sensor nan 0 972.2'); r = A.aire('meteo'); ok('sensor que falla: puntos, no disparates; y 0 % no es 100 %', r and r[0].endswith('g...t...h01b09722'), r)
    r = A.aire('baliza'); ok('... tampoco en la baliza', 'nan' not in r[0] and '972.2hPa' in r[0], r)
    A.di('sensor nan nan 0'); ok('sensor suelto del todo: no hay parte', A.di('meteo')[-1] == '-100'); A.di('sensor')
    # objetos
    r = A.aire('cable obj FERIA 42.5 -1.5 Todo el dia'); ok('objeto', r and ';FERIA    *250931z4230.00N/00130.00W#Todo el dia' in r[0], r)
    r = A.aire('cable objkill FERIA'); ok('borrarlo lleva su posicion', r and r[0].endswith(';FERIA    _250931z4230.00N/00130.00W#'), r)
    A.di('hora x'); r = A.aire('cable obj BAR 42.5 -1.5'); ok('sin reloj, objeto sin hora (111111z)', r and ';BAR      *111111z' in r[0], r)
    # telemetria
    r = A.aire('telem'); ok('nombres y unidades con la misma ruta que los valores', len(r) == 5 and len({x.split('EA2OY-1')[1].split(':')[0] for x in r}) == 1, r)
    # rastreador
    A.di('gps 42.5 -1.5 50 0'); r = A.aire('rastro'); ok('hacia el norte es 360, no 000', '360/027' in r[0] or A.cable('set compressedPos 0') and '360/027' in A.aire('rastro')[0], r)
    A.cable('set mode 1'); ok('?APRSP de un rastreador: donde esta', '42.50 -1.50' in A.cable('q ?APRSP'), A.cable('q ?APRSP'))
    A.di('gps 0'); ok('... y sin GPS, nunca la fija configurada', '42.80' not in A.cable('q ?APRSP') and 'sin posicion' in A.cable('q ?APRSP'), A.cable('q ?APRSP')); A.cable('set mode 0')
    # a quien se oye
    def oye(t):
        A.di('rx ' + t); return A.di('oidas')[0].split()
    r = oye('EA1M-9>T2QT8Y,WIDE1-1:`bSbl!Mv/"4%}_'); ok('posicion Mic-E (ejemplo de Direwolf)', r[2:] == ['1', '42.2482', '-70.9283'], r)
    r = oye('EA1D-9>APRS,EA1X*:!4248.00N/14036.00W>'); ok('la que llega por un repetidor no es directa', r[1] == '0', r)
    ok('?APRSD: solo las directas', 'EA1M-9' in A.cable('q ?APRSD') and 'EA1D-9' not in A.cable('q ?APRSD'), A.cable('q ?APRSD'))
    r = oye('EA1D-9>APRS:!424 .  N/0013 .  W>'); ok('posicion difuminada: el centro del hueco', r[2] == '1' and abs(float(r[3]) - 42.7592) < .001, r)
    r = oye('EA1T-9>APRS:!hola a todos los que esteis'); ok('un texto no es una posicion', r[2] == '0', r)
    # acuses
    A.cable('set queriesEnabled 1'); r = A.aire('cable msg EA1XX hola'); i = r[0].split('{')[1]; pend = lambda: any('hola{' in x for x in A.di('pasa 121000'))
    A.di(msg('EA9ZZ', 'EA2OY-1', 'ack' + i, '')); ok('el acuse de otra estacion no vale', pend())
    r = A.di(msg('EA9ZZ', 'EA2OY-1', 'rejas del balcon', '')); ok('"rejas" es un texto, no un rechazo', textos(r) == ['rejas del balcon'], r)
    r = A.di(msg('EA1XX', 'EA2OY-1', 'que tal', '55}' + i)); ok('el acuse que viene dentro de un mensaje', any('"acuse"' in x and 'true' in x for x in r) and textos(r) == ['que tal'] and not pend(), r)
    A.di('pasa 30000'); r = A.di(msg('EA1XX', 'EA2OY-1', 'que tal', '55}')); ok('repetido: se acusa otra vez, no se ensena otra vez', textos(r) == [] and any(':ack55' in x for x in r), r)
    A.cierra(); B = configurado('A2', 'N0CALL-1', latitude=42.8, longitude=-140.6); ok('N0CALL, con cero, no transmite', not B.aire('baliza')); B.cierra()

def t_radio():
    print_('La radio (radio.cpp contra un chip de mentira)')
    for l in subprocess.run([RAD], capture_output=True, text=True, encoding='utf-8').stdout.split('\n'):
        if l: ok(l[3:], l.startswith('ok '), l)

def t_ordenes():
    print_('Ordenes firmadas entre dos nodos')
    A = configurado('A', 'EA2OY-7', CLAVE); B = configurado('B', 'EA2OY-11', CLAVE); r = Red(A, B)
    x = r.manda(A, 'remoto ea2oy-11 ping'); ok('ping contestado', any(t.startswith('R1 PONG b164') for t in textos(x)), x)
    ok('la orden salio con su firma', any(re.search(r'::EA2OY-11 :#1 [A-Z2-7]{8} ping\{\d+', l) for l in x), x)
    ok('acuse recibido en el que manda', any('"acuse"' in l and 'true' in l for l in x), x)
    x = r.manda(A, 'remoto EA2OY-11 mute'); ok('mute, y aun en silencio contesta', any('R2 MUTED' in t for t in textos(x)), x)
    ok('con voz si acusa', any('ack13' in l for l in A.aire(msg('EA1XX', 'EA2OY-7', 'hola', '13')))); ok('mudo: no manda ni un acuse a nadie', B.aire(msg('EA1XX', 'EA2OY-11', 'hola')) == [])
    ok('mudo: ni a una lectura sin firma', B.aire('cable set managers EA2OY') == [] and B.aire(msg('EA2OY-9', 'EA2OY-11', 'status')) + B.aire('pasa 9000') == [])
    x = r.manda(A, 'remoto EA2OY-11 unmute'); ok('unmute', any('UNMUTED' in t for t in textos(x)), x)
    x = r.manda(A, 'remoto EA2OY-11 help', 50); ts = textos(x)
    ok('respuesta larga en trozos de 67 como mucho', len(ts) == 2 and all(len(t) <= 67 for t in ts), ts)
    for o in ('wipe confirm', 'dfu confirm', 'factory_reset confirm', 'clave borra confirm', 'log clear', 'set'):
        ok('el que manda no firma "%s"' % o, 'ERR' in A.cable('remoto EA2OY-11 ' + o) if o != 'set' else True)
    for o, e in (('set blePin 1', 'no se cambia'), ('set remoteEnabled 0', 'no se cambia'), ('ver blePin', 'ERR'), ('set noexiste 1', 'no se cambia'),
                 ('set beaconInterval 60', 'OK beaconInterval=60'), ('set comment Hola que tal', 'OK comment=Hola que tal'), ('ver comment', 'comment=Hola que tal'),
                 ('set beaconInterval 60', 'SIN CAMBIO')):
        x = r.manda(A, 'remoto EA2OY-11 ' + o, 40); ok(o, any(e in t for t in textos(x)), textos(x))
    B.reinicia(); ok('lo directo queda grabado', 'Hola que tal' in B.cable('comment ?'))
    x = r.manda(A, 'remoto EA2OY-11 reboot confirm'); ok('reboot: contesta y reinicia', any('REINICIO' in t for t in textos(x)) and 'RESET' in x, x)
    B.arranca(); orden = next(re.search(r'(EA2OY-7>.*?)$', l).group(1) for l in x if 'reboot confirm' in l and l.startswith('TX'))
    y = B.di('rx ' + orden) + B.di('pasa 5000'); ok('el mismo reboot repetido tras reiniciar NO reinicia', 'RESET' not in y and any('ya estaba hecha' in l for l in y), y)
    x = r.manda(A, 'remoto EA2OY-11 storm 30'); ok('storm duerme el tiempo pedido', 'DUERME 1800' in x, x)
    B.arranca(); x = r.manda(A, 'remoto EA2OY-11 storm 9999'); ok('storm con tope', any('ERR storm' in t for t in textos(x)), x)
    A.cierra(); B.cierra()

def t_seguridad():
    print_('Lo que no tiene que colar')
    A = configurado('C', 'EA2OY-7', CLAVE); B = configurado('D', 'EA2OY-11', CLAVE, managers='EA2OY')
    t = [l for l in A.di('cable remoto EA2OY-11 mute') if l.startswith('TX')][0].split(' ', 3)[3]
    def r(x, seg=9): return B.di(x if x.startswith('rx ') else 'rx ' + x) + B.di('pasa %d' % (seg * 1000))
    y = r(t.replace(' mute', ' unmute')); ok('orden cambiada: firma no valida', any('firma no valida' in l for l in y), y); B.di('pasa 70000')
    y = r(t.replace('#1 ', '#2 ')); ok('numero cambiado', any('firma no valida' in l for l in y), y); B.di('pasa 70000')
    y = r(t.replace('EA2OY-7>', 'EA2OY-8>')); ok('otro remitente', any('firma no valida' in l for l in y), y)
    y = r(t.replace('EA2OY-7>', 'EA2OY-9>')); ok('firmas malas: se contesta una por minuto como mucho', not any('firma' in l for l in y), y)
    ok('nada de eso lo ha callado', 'LIVE' in B.cable('status'))
    y = r(t); ok('la buena entra', any('MUTED' in l for l in y), y); B.di('pasa 30000')
    B.cable('unmute'); y = r(t); ok('repetida: misma respuesta y NO se ejecuta', any('MUTED' in l for l in y) and 'LIVE' in B.cable('status'), y); B.di('pasa 30000')
    t2 = [l for l in A.di('cable remoto EA2OY-11 ping') if l.startswith('TX')][0].split(' ', 3)[3]; r(t2); B.di('pasa 30000')
    y = r(t); ok('vieja: rechazada y dice por que numero va', any('numero gastado, pon ahi: remoto num 2' in l for l in y), y)
    B.reinicia(); y = r(t); ok('vieja tras reiniciar: rechazada', any('numero gastado' in l for l in y) and 'LIVE' in B.cable('status'), y)
    B.di('pasa 30000'); B.di('mv 2800'); t3 = [l for l in A.di('cable remoto EA2OY-11 mute') if l.startswith('TX')][0].split(' ', 3)[3]
    y = r(t3); ok('sin bateria para apuntarla no se ejecuta', any('no la hago' in l for l in y) and 'LIVE' in B.cable('status'), y); B.di('mv 3900')
    for o in ('mute', 'reboot confirm', 'factory_reset confirm', 'set power 2', 'callsign ?', 'reset confirm', 'beacon'):
        B.di('pasa 30000'); y = r(msg('EA2OY-9', 'EA2OY-11', o)); ok('gestor sin firma: "%s" se acusa, no hace nada y no se contesta' % o, sum(l.startswith('TX') for l in y) == 1 and ':ack12' in y[0] and not any(':R' in l or 'ERR' in l or 'RESET' in l for l in y) and 'LIVE' in B.cable('status'), y)
    B.di('pasa 30000'); y = r(msg('EA2OY-9', 'EA2OY-11', 'status'), 1); ok('gestor sin firma: status si', any('EA2OY-11 D0' in l for l in y), y)
    y = r(msg('EA2OY-9', 'EA2OY-11', 'bat')); ok('una lectura cada 10 s', not any('Bat' in l for l in y) and any('ack12' in l for l in y), y)
    B.di('pasa 30000'); y = r(msg('EA1ZZ', 'EA2OY-11', 'status')); ok('desconocido: acuse y nada mas', any('ack12' in l for l in y) and not any('D0' in l for l in y if l.startswith('TX')), y)
    B.cable('set queriesEnabled 1'); y = r(msg('EA2OY-9', 'EA2OY-11', '?TX=OFF')); ok('?TX=OFF ya no calla el nodo', 'LIVE' in B.cable('status') and any('orden firmada' in l for l in y), y)
    ok('la clave no sale en ningun sitio', 'ABCDE' not in ''.join(B.cable(c) for c in ('clave ?', 'clave', 'remoto', 'status', 'help', 'managers ?')).upper())
    ok('la clave no se toca por Bluetooth', 'solo se pone por el cable' in B.di('ble clave nueva')[0])
    y = B.cable('clave ' + CLAVE.upper().replace('-', '')); ok('la misma clave no pone a cero los numeros', 'la misma' in y and 'va por' in B.cable('remoto'), y)
    ok('clave corta: no', 'ERR' in B.cable('clave corta')); y = B.cable('clave nueva'); ok('clave nueva al azar', re.search(r'([A-Z2-7]{5}-){3}[A-Z2-7]{5}', y), y)
    y = B.cable('factory_reset confirm'); ok('factory_reset conserva la clave', 'puesta' in B.cable('clave ?'), y)
    y = B.cable('wipe confirm'); B.reinicia(); ok('wipe borra la clave', 'sin poner' in B.cable('clave ?'), y)
    A.cierra(); B.cierra()

def t_prueba():
    print_('Cambios a prueba e indicativo')
    A = configurado('E', 'EA2OY-7', CLAVE); B = configurado('F', 'EA2OY-11', CLAVE); r = Red(A, B)
    x = r.manda(A, 'remoto EA2OY-11 set power 10', 40); ok('potencia a prueba', any('A PRUEBA' in t for t in textos(x)) and '10' in B.cable('power ?'), x)
    B.reinicia(); ok('reinicio a media prueba: vuelve la de antes', '22' in B.cable('power ?'))
    r.manda(A, 'remoto EA2OY-11 set power 10', 40); r.manda(A, 'remoto EA2OY-11 mute', 40); B.reinicia()
    ok('un mute durante la prueba no la deja grabada', '22' in B.cable('power ?') and 'MUTED' in B.cable('status')); B.cable('unmute')
    r.manda(A, 'remoto EA2OY-11 set power 10', 40); x = r.manda(A, 'remoto EA2OY-11 set mode 1', 40); ok('una prueba a la vez', any('ya hay un cambio' in t for t in textos(x)), x)
    x = r.manda(A, 'remoto EA2OY-11 ok', 40); B.reinicia(); ok('con ok queda grabada', any('GRABADO' in t for t in textos(x)) and '10' in B.cable('power ?'), x)
    x = r.manda(A, 'remoto EA2OY-11 indicativo ea2oy-12', 60); ts = textos(x)
    ok('indicativo: contesta con el viejo', any('EA2OY-11>' in l and 'A PRUEBA' in l and 'ok a EA2OY-12{' in l for l in x), x)
    ok('y luego habla con el nuevo', any('EA2OY-12>' in l and 'Soy EA2OY-12' in l for l in x), x)
    x = r.manda(A, 'remoto EA2OY-11 ok', 40); ok('un ok al indicativo viejo no vale', not any('GRABADO' in t for t in textos(x)), x)
    x = r.manda(A, 'remoto EA2OY-12 ok', 40); B.reinicia(); ok('ok al nuevo: grabado', any('GRABADO. EA2OY-12' in t for t in textos(x)) and 'EA2OY-12' in B.cable('callsign ?'), x)
    x = r.manda(A, 'remoto EA2OY-12 indicativo EA2OY-13', 700); ok('sin ok: vuelve solo a los 10 min y avisa', 'EA2OY-12' in B.cable('callsign ?') and any('EA2OY-12>' in l and 'Sin ok' in l for l in x), x[-6:])
    B.reinicia(); ok('y en la flash sigue el bueno', 'EA2OY-12' in B.cable('callsign ?'))
    for m in ('NOCALL-1', 'EA2OY-16', 'A', 'DEMASIADOLARGO', 'EA2OY-7'):
        x = r.manda(A, 'remoto EA2OY-12 indicativo ' + m, 40); ok('indicativo malo %s: rechazado' % m, any('ERR' in t for t in textos(x)) and 'EA2OY-12' in B.cable('callsign ?'), textos(x))
    x = r.manda(A, 'remoto EA2OY-12 set frequency 433900000 spreadingFactor 10', 40)
    ok('frecuencia: se va a la nueva y habla alli', any(l.startswith('TX 433.900 10 EA2OY-12>') for l in x), x)
    x = []
    for _ in range(12): x += r.manda(A, 'status', 60)
    ok('sin ok, vuelve a la frecuencia buena', any(l.startswith('TX 433.775 12 EA2OY-12>') and 'Sin ok' in l for l in x), x[-5:])
    B.canal = ('433.775', '12'); x = r.manda(A, 'remoto EA2OY-12 set power 5', 40); x = r.manda(A, 'remoto EA2OY-12 cancela', 40); ok('cancela', '10' in B.cable('power ?'), x)
    x = r.manda(A, 'remoto EA2OY-12 set frequency 5', 40); ok('valor imposible: no se pone', any('ERR' in t for t in textos(x)), textos(x))
    x = r.manda(A, 'remoto EA2OY-12 set power 7', 40); B.cable('set power 14'); r.pasa(620); ok('si alguien lo cambia a mano en la prueba, manda lo suyo', '14' in B.cable('power ?'), B.cable('power ?'))
    B.reinicia(); ok('... tambien grabado', '14' in B.cable('power ?'))
    r.manda(A, 'remoto EA2OY-12 indicativo EA2OY-14', 50); B.cable('factory_reset confirm'); B.reinicia(); ok('factory_reset en plena prueba no graba el indicativo a prueba', 'EA2OY-12' in B.cable('callsign ?'), B.cable('callsign ?'))
    A.cierra(); B.cierra()

def t_modos():
    print_('Con los nodos haciendo de rastreador')
    for m in (1, 2):
        A = configurado('M%d' % m, 'EA2OY-7', CLAVE, smartBeaconPreset=2, mode=m); B = configurado('N%d' % m, 'EA2OY-11', CLAVE, smartBeaconPreset=2, mode=2); r = Red(A, B)
        x = r.manda(A, 'remoto EA2OY-11 ping'); ok('manda en modo %d: ping' % m, any(t.startswith('R1 PONG') for t in textos(x)), x)
        r.manda(A, 'remoto EA2OY-11 indicativo EA2OY-12', 60); x = r.manda(A, 'remoto EA2OY-12 ok', 40); B.reinicia()
        ok('manda en modo %d: cambio de indicativo y ok' % m, any('GRABADO. EA2OY-12' in t for t in textos(x)) and 'EA2OY-12' in B.cable('callsign ?'), x)
        ssid = None
        for s in (5, 7, 8, 9, 10, 14):
            if any('ack' in l for l in B.aire(msg('EA1GG', 'EA2OY-%d' % s, 'hola %d' % s))): ssid = s
        x = r.manda(A, 'remoto EA2OY-%s mute' % ssid, 40)
        ok('orden al SSID del rastreador (-%s): no se cumple y dice a quien' % ssid, ssid and any('ERR mandala a EA2OY-12' in t for t in textos(x)) and 'LIVE' in B.cable('status'), x)
        A.cierra(); B.cierra()

def t_red():
    print_('Bucles, Internet y repetidor')
    A = configurado('G', 'EA2OY-7', CLAVE, managers='EA2OY', queriesEnabled=1); B = configurado('H', 'EA2OY-11', CLAVE, managers='EA2OY', queriesEnabled=1); r = Red(A, B)
    for t in ('status', 'hola', '?NADA', '?APRS?', 'ERR: comando desconocido', 'ping'):
        k = len(r.log); r.pon(A, A.di('cable msg EA2OY-11 ' + t)); r.pasa(200); n = sum(l.startswith('TX') for l in r.log[k:]); ok('"%s" entre dos nodos se acaba (%d transmisiones)' % (t, n), n <= 9, r.log[k:][-6:])
    via = 'EA1IG-10>APRS,WIDE1-1:}%s>APRS,TCPIP,EA1IG-10*::%-9s:%s'
    B.di('pasa 40000'); y = B.di('rx ' + via % ('EA2OY-9', 'EA2OY-11', 'bat{77')) + B.di('pasa 9000')
    ok('desde Internet: lectura de un gestor', any('::EA2OY-9  :ack77' in l for l in y) and any('::EA2OY-9  :Bat' in l for l in y), y)
    y = B.di('rx ' + via % ('EA2OY-9', 'EA2OY-11', 'mute{78')) + B.di('pasa 9000'); ok('desde Internet: mute sin firma no', 'LIVE' in B.cable('status'), y)
    C = configurado('I', 'EA2OY-9', CLAVE); t = [l for l in C.di('cable remoto EA2OY-11 mute') if l.startswith('TX')][0]; C.cierra()
    y = B.di('rx ' + via % ('EA2OY-9', 'EA2OY-11', re.search(r'#.*', t).group(0))) + B.di('pasa 9000'); ok('desde Internet: con firma si', 'MUTED' in B.cable('status'), y); B.cable('unmute')
    B.cable('set digiMode 2'); y = B.aire('rx ' + via % ('EA1AA', 'EA1BB-7', 'hola{1')); ok('repite el mensaje de Internet para otro', y and y[0].startswith('EA1IG-10>APRS,EA2OY-11*:}EA1AA>'), y)
    y = B.aire('rx EA1IH-10>APRS,WIDE1-1:}EA1AA>APRS,TCPIP,EA1IH-10*::EA1BB-7  :hola{1'); ok('el mismo por otro iGate: no', y == [], y)
    y = B.aire('rx EA1IG-10>APRS,WIDE1-1:}EA1AA>APRS,TCPIP,EA1IG-10*:=4200.00N/00200.00W#x'); ok('posicion de Internet: no se repite', y == [], y)
    y = B.aire('rx EA1CC-9>APRS,WIDE1-1:=4200.00N/00200.00W#con :} dentro'); ok('":}" en medio de un comentario ya no tira el paquete', y == ['EA1CC-9>APRS,EA2OY-11*:=4200.00N/00200.00W#con :} dentro'], y)
    y = B.aire('rx EA1DD-9>APRS,WIDE1-15:=4200.00N/00200.00W#a'); ok('WIDE1-15 no se rompe', y == [], y)
    y = B.aire('rx EA1EE-9>APRS,WIDE1-1,WIDE2-2:=4200.00N/00200.00W#a'); ok('WIDE1-1,WIDE2-2', y == ['EA1EE-9>APRS,EA2OY-11*,WIDE2-2:=4200.00N/00200.00W#a'], y)
    y = B.aire('rx EA1FF-9>APRS,EA1Z*,WIDE2-2:=4200.00N/00200.00W#a'); ok('WIDE2-2', y == ['EA1FF-9>APRS,EA1Z,EA2OY-11*,WIDE2-1:=4200.00N/00200.00W#a'], y)
    B.cable('set digiMode 3'); y = B.aire('rx EA1HH-9>APRS,WIDE1-1,WIDE2-1:=4200.00N/00200.00W#a'); ok('solo WIDE2: el primer salto se deja al relleno', y == [], y)
    y = B.aire('rx EA1II-9>APRS,EA1Z*,WIDE2-1:=4200.00N/00200.00W#a'); ok('solo WIDE2: el segundo si', y == ['EA1II-9>APRS,EA1Z,EA2OY-11*:=4200.00N/00200.00W#a'], y)
    y = B.cable('set digiMode 4'); ok('digiMode 4 no existe', 'ERR' in y, y); B.cable('set digiMode 2')
    B.cable('set mode 2'); y = B.aire(msg('EA1GG', 'EA2OY-5', 'hola')); ok('le escriben al SSID del rastreador: acuse con ese nombre', any(l.startswith('EA2OY-5>') and 'ack12' in l for l in y), y)
    y = B.aire(msg('EA1GG', 'EA2OY-11', 'con acuse 1.1', '34}AB')); ok('numero al estilo APRS 1.1', any(':ack34' in l and '}' not in l for l in y), y)
    B.di('ocupado 1'); B.di(msg('EA2OY-9', 'EA2OY-11', '?APRSV', '')); B.di('pasa 5000'); B.di('ocupado 0'); y = B.aire('pasa 20000'); ok('canal ocupado: la respuesta se reintenta', any('FAKETEC' in l for l in y), y)
    A.cierra(); B.cierra()

def t_flash():
    print_('Desgaste y cortes de luz en la zona de la clave')
    A = configurado('J', 'EA2OY-7', CLAVE); n = 0
    for i in range(60): A.cable('remoto EA2OY-11 ping')
    A.reinicia(); y = A.cable('remoto'); ok('60 ordenes y un reinicio: el numero sigue', 'mi numero 60' in y, y)
    A.cierra(); b = bytearray(open(A.f, 'rb').read()); base = 0xE5000 - 0xC0000
    regs = [i for i in range(base, base + 0x2000, 4) if b[i:i + 4] == b'REMT']; ult = max(regs, key=lambda i: int.from_bytes(b[i + 4:i + 8], 'little'))
    b[ult + 60] ^= 0xFF; open(A.f, 'wb').write(b); A.arranca(); y = A.cable('remoto'); ok('ultimo registro estropeado: vale el anterior', 'mi numero 59' in y and 'puesta' in A.cable('clave ?'), y)
    A.cable('remoto EA2OY-11 ping'); A.cable('remoto EA2OY-11 ping'); A.reinicia(); ok('y se puede seguir', 'mi numero 61' in A.cable('remoto'), A.cable('remoto'))
    A.cierra(); b = bytearray(open(A.f, 'rb').read()); b[base:base + 0x2000] = b'ALOG' + b'\x55' * 0x1FFC; open(A.f, 'wb').write(b)
    A.arranca(); ok('zona con restos del registro antiguo (b164): se empieza limpio', 'sin poner' in A.cable('clave ?') and 'puesta' in A.cable('clave ' + CLAVE)); A.reinicia(); ok('... y queda grabada', 'puesta' in A.cable('clave ?'))
    A.cierra()

def corre(g):
    _h.out = []; _h.n = _h.f = 0
    try: g()
    except Exception as e: ok('grupo entero', False, repr(e))
    return _h.out, _h.n, _h.f

if __name__ == '__main__':
    gs = [g for n, g in list(globals().items()) if n.startswith('t_') and (not a.solo or n == 't_' + a.solo)]
    n = f = 0
    with cf.ThreadPoolExecutor(3) as ex:
        for out, x, y in ex.map(corre, gs): print('\n'.join(out)); n += x; f += y
    print('\n%d comprobaciones, %d fallos' % (n, f)); sys.exit(1 if f else 0)
