# -*- coding: utf-8 -*-
"""El iGate en el PC: las reglas, el nodo entero (con una red de mentira) y la conexion de verdad
por TCP contra un servidor APRS-IS simulado aqui mismo. No sale a Internet ni toca ningun aparato.
    python tools/prueba_remoto/prueba_igate.py --zig RUTA\\zig.exe [--obra CARPETA]"""
import argparse, concurrent.futures as cf, glob, json, os, socket, subprocess, sys, tempfile, threading, time
AQUI = os.path.dirname(os.path.abspath(__file__)); RAIZ = os.path.dirname(os.path.dirname(AQUI)); SRC = RAIZ + '/src/'
a = argparse.ArgumentParser(); a.add_argument('--zig', required=True); a.add_argument('--obra'); a = a.parse_args()
O = os.path.join(a.obra or tempfile.gettempdir(), 'prueba_igate'); os.makedirs(O, exist_ok=True)
os.environ.setdefault('ZIG_GLOBAL_CACHE_DIR', os.path.join(O, 'zc')); os.environ.setdefault('ZIG_LOCAL_CACHE_DIR', os.path.join(O, 'zl'))
J = glob.glob(RAIZ + '/.pio/libdeps/*/ArduinoJson/src')[0]
FL = ['-std=gnu++17', '-Wall', '-Wno-int-to-pointer-cast', '-Wno-unused-function', '-Wno-unused-variable', '-I' + AQUI, '-I' + SRC, '-I' + J, '-DFAKETEC_BOARD_FAKETEC',
      '-DFAKETEC_RADIO_SX1262', '-DHAS_OLED=1', '-DBLE_FUERA=1', '-DAPP_VERSION_STR="t"', '-DAPP_BUILD_NUM="b0"', '-DARDUINOJSON_ENABLE_ARDUINO_STRING=1', '-D_CRT_SECURE_NO_WARNINGS']
IG = AQUI + '/igate/'; CON = ['-DCON_IGATE=1']
NODO = [SRC + n + '.cpp' for n in 'remoto_nucleo remoto ax25 config nvm store lastpos flog aprs cli igate igate_nucleo'.split()] + [AQUI + '/nodo.cpp']
RED = ['-I' + IG, '-DWIN32_LEAN_AND_MEAN', '-DNOMINMAX', '-Wno-deprecated-declarations']
def obj(f, extra, pre):
    o = os.path.join(O, pre + os.path.basename(f)[:-4] + '.o')
    nuevo = max(map(os.path.getmtime, glob.glob(SRC + '*.h') + glob.glob(AQUI + '/*.h') + glob.glob(IG + '*.h') + [f]))
    if os.path.exists(o) and os.path.getmtime(o) > nuevo: return o, 0, ''
    r = subprocess.run([a.zig, 'c++', '-c'] + FL + extra + [f, '-o', o], capture_output=True, text=True, encoding='utf-8', errors='replace')
    return o, r.returncode, r.stderr
T = [(f, CON, 'n_') for f in NODO] + [(SRC + 'igate_nucleo.cpp', [], 'v_'), (IG + 'prueba_nucleo.cpp', [], 'v_'),
     (SRC + 'igate_red.cpp', CON + RED + ['-DIG_SEG=20u', '-include', IG + 'reloj_real.h'], 'r_'), (IG + 'prueba_red.cpp', RED, 'r_')]
with cf.ThreadPoolExecutor(min(6, os.cpu_count() or 4)) as ex: rs = list(ex.map(lambda t: obj(*t), T))
for o, c, e in rs:
    if e.strip(): print(e[:3000])
    if c: sys.exit('no compila: ' + o)
ob = [r[0] for r in rs]; n = len(NODO); E = {k: os.path.join(O, k + '.exe') for k in ('nodo', 'nucleo', 'red')}
def enlaza(x): subprocess.run([a.zig, 'c++'] + x[1] + ['-o', E[x[0]]] + x[2], check=True)
with cf.ThreadPoolExecutor(3) as ex: list(ex.map(enlaza, [('nodo', ob[:n], []), ('nucleo', ob[n:n + 2], []), ('red', ob[n + 2:] + [ob[n]], ['-lws2_32'])]))

bien = mal = 0; cerrojo = threading.Lock()
def ok(q, c, x=''):
    global bien, mal
    with cerrojo:
        bien += bool(c); mal += not c
        print(('  bien   ' if c else '  FALLO  ') + q + ('' if c else '   -> ' + str(x)[:600]))
class P:
    def __init__(s, exe, *ar): s.p = subprocess.Popen([exe, *ar], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, encoding='utf-8')
    def di(s, l):
        s.p.stdin.write(l + '\n'); s.p.stdin.flush(); r = []
        while True:
            x = s.p.stdout.readline()
            if not x: raise RuntimeError('ha muerto con: ' + l)
            x = x.rstrip('\n')
            if x == '.': return r
            r.append(x)
    def cierra(s): s.p.stdin.close(); s.p.wait()
class Nodo(P):
    def __init__(s, nom, nuevo=True):
        s.f = os.path.join(O, nom + '.bin')
        if nuevo and os.path.exists(s.f): os.remove(s.f)
        super().__init__(E['nodo'], s.f)
    def c(s, l): return '\n'.join(s.di('cable ' + l))
    def j(s): return json.loads([x for x in s.di('json') if x.startswith('{')][0])
def ISs(r): return [x[3:] for x in r if x.startswith('IS ')]
def TX(r): return [x.split(' ', 3)[3] for x in r if x.startswith('TX ')]
CALL = 'X0XXX-10'
def listo(nom, **k):
    n = Nodo(nom)
    for c, v in {'callsign': CALL, 'digiMode': 0, 'mode': 0, 'wifiSsid': 'CASA', 'wifiPass': 'clavebuena', 'aprsPasscode': PASO, 'igateOn': 1, **k}.items():
        r = n.c('set %s %s' % (c, v)); assert 'OK' in r, r
    n.di('internet 1'); return n
PASO = '11146'   # de un indicativo inventado
def men(para, t): return ':%-9s:%s' % (para, t)

def t_nucleo():
    r = subprocess.run([E['nucleo']], capture_output=True, text=True, encoding='utf-8')
    for l in r.stdout.split('\n'):
        if l: ok(l.split(' ', 1)[1], l.startswith('ok '), l)

def t_ajustes():
    n = Nodo('aj'); n.c('set callsign ' + CALL)
    r = n.c('set wifiPass secretisima'); ok('la clave no se repite al ponerla', 'secretisima' not in r and 'OK' in r, r)
    n.c('set wifiSsid CASA'); ok('cambiar de red olvida la clave de la anterior', not n.j()['wifiPassPuesta'])
    n.c('set wifiPass secretisima'); n.c('set aprsPasscode ' + PASO + ''); j = n.j()
    ok('al leer la configuracion, las claves van vacias', j['wifiPass'] == '' and j['aprsPasscode'] == '' and j['wifiPassPuesta'] and j['aprsPasscodePuesto'], j)
    ok('ni preguntando por ellas', 'secretisima' not in n.c('wifiPass ?') + n.c('status') + n.c('igate') and PASO not in n.c('aprsPasscode ?'))
    n.di('pon ' + json.dumps({k: v for k, v in j.items() if k != 'igate'})); ok('leer y volver a guardar no las borra', n.j()['wifiPassPuesta'] and n.j()['aprsPasscodePuesto'])
    n.cierra(); n = Nodo('aj', False); ok('siguen ahi al reiniciar', n.j()['wifiPassPuesta'] and n.j()['aprsPasscodePuesto'] and n.j()['wifiSsid'] == 'CASA')
    n.di('pon {"wifiPass":"-"}'); ok('"-" es red abierta', not n.j()['wifiPassPuesta'])
    for m in ({'wifiPass': 'corta'}, {'wifiPass': 'x' * 65}, {'wifiSsid': 'x' * 33}, {'aprsServer': 'a b'}, {'aprsServer': ''}, {'aprsPort': 0}, {'aprsPort': 70000}, {'aprsPasscode': '12a'}, {'aprsPasscode': '123456'}, {'aprsFilter': 'x' * 100}, {'igOidaMin': 5}):
        r = n.di('pon ' + json.dumps(m)); ok('se rechaza %s' % list(m.items())[0].__repr__()[:40], r[0].startswith('0 '), r)
    r = n.di('pon {"aprsFilter":"m/10\\nuser X"}'); ok('un salto de linea en el filtro no cuela otra orden', '\n' not in n.j()['aprsFilter'] and 'm/10.user X' == n.j()['aprsFilter'], n.j()['aprsFilter'])
    n.di('pon {"aprsPasscode":' + PASO + ',"trackerSleep":true,"mode":1}'); ok('sin iGate, dormir entre balizas se respeta', n.j()['trackerSleep'])
    r = n.di('pon {"igateOn":true}') + n.di('pasa 500'); ok('con iGate no', not n.j()['trackerSleep']); ok('y la red se pone en marcha', any(x.startswith('RED on=1') for x in r), r)
    # lo mas largo que admite todo a la vez, y lleno de comillas
    q = '"' * 200
    r = n.di('pon ' + json.dumps({'wifiSsid': q[:32], 'wifiPass': q[:63], 'wifiSsid2': q[:31] + 'x', 'wifiPass2': q[:63], 'aprsServer': 'a' * 47, 'aprsFilter': q[:99], 'comment': q[:63], 'status': q[:63], 'blacklist': q[:60], 'managers': q[:60], 'sleepMsg': q[:60], 'msgText': q[:60]}))
    b = n.j(); n.cierra(); n = Nodo('aj', False); d = n.j(); ok('la configuracion mas larga posible cabe en la flash', r[0].startswith('1') and d['aprsFilter'] == q[:99] and d['wifiSsid2'] == b['wifiSsid2'] and d['wifiPass2Puesta'], r)
    n.cierra(); n = Nodo('pega'); n.c('set igateOn 1')
    for c, v, m in (('callsign', CALL, 'indicativo'), ('wifiSsid', 'CASA', 'WiFi'), ('aprsPasscode', '1', 'falta el passcode'), ('aprsPasscode', PASO, 'no es de ese')):
        r = n.di('pasa 300'); x = n.c('igate'); y = n.di('pantalla'); ok('cabe en la pantalla: ' + m, m.split()[0] in ' '.join(y) and max(map(len, y)) <= 23, y); ok('dice lo que falta: ' + m, m in x and not any('on=1' in y for y in r), x); n.c('set %s %s' % (c, v))
    r = n.di('pasa 300'); ok('con todo puesto, llama', any('RED on=1 CASA rotate.aprs2.net:14580 ' + CALL in x for x in r), r)
    ok('sin cambios no se vuelve a llamar', not n.di('pasa 5000')); n.c('set comment hola'); ok('ni por un ajuste que no es de la red', not n.di('pasa 1000')); 
    ok('N0CALL, con cero, tampoco vale', 'indicativo' in (n.c('set callsign N0CALL-10') + '\n'.join(n.di('pasa 500')) + n.c('igate')) and not TX(n.di('baliza'))); n.cierra()

def t_sube():
    n = listo('sube')
    r = n.di('rx EA1AAA-9>APLT00,WIDE1-1:>hola'); ok('lo oido sube', ISs(r) == ['EA1AAA-9>APLT00,WIDE1-1,qAR,%s:>hola' % CALL], r)
    ok('y no gasta radio', not TX(r)); ok('la copia de otro repetidor no sube otra vez', not ISs(n.di('rx EA1AAA-9>APLT00,EA2X-1*:>hola')))
    ok('NOGATE, RFONLY y lo que baja otro iGate: no', not ISs(n.di('rx EA1AAA>A,NOGATE:>1') + n.di('rx EA1AAA>A,RFONLY:>2') + n.di('rx EA3X>A,WIDE1-1:}EA4Z>B,TCPIP,EA3X*:>3')))
    n.c('set blacklist EA9*'); ok('la lista negra tampoco sube', not ISs(n.di('rx EA9BAD>A:>1')))
    r = n.di('rx EA1AAA-9>APLT00:' + men(CALL, 'hola{5')); ok('un mensaje para el nodo no sube, y se contesta solo por radio', not ISs(r) and any(':ack5' in x for x in TX(r)), r)
    r = n.di('rx EA1AAA-9>APLT00:' + men('EA5Z', 'a{6')); ok('uno para otro, si', ISs(r) == ['EA1AAA-9>APLT00,qAR,%s:%s' % (CALL, men('EA5Z', 'a{6'))], r)
    n.c('set igMeta 1'); r = n.di('rx EA1AAA-9>APLT00:>meta'); ok('con is2-meta: la senal delante, en el mismo envio', r[0].startswith('IS #is2-meta rx_rssi_dbm=-90') and any('qAR' in x for x in r), r)
    n.c('set igMeta 0'); n.c('set igMsgRf 0'); ok('si no baja mensajes, qAO', 'qAO' in ISs(n.di('rx EA1AAA-9>APLT00:>q1'))[0])
    n.c('set igMsgRf 1'); n.c('mute'); ok('en silencio tambien qAO', 'qAO' in ISs(n.di('rx EA1AAA-9>APLT00:>q2'))[0]); n.c('unmute')
    n.di('internet 0'); ok('sin red no sube ni se guarda para luego', not ISs(n.di('rx EA1AAA-9>APLT00:>q3') + n.di('internet 1') + n.di('pasa 2000')))
    n.c('set digiMode 1'); r = n.di('rx EA1AAA-9>APLT00,WIDE1-1:>las dos cosas'); ok('repetidor e iGate a la vez', len(ISs(r)) == 1 and TX(r) == ['EA1AAA-9>APLT00,%s*:>las dos cosas' % CALL], r)
    n.cierra()

def t_propio():
    n = listo('prop', latitude=42.8, longitude=-140.6, comment='HOLA', beaconInterval=15)
    r = n.di('pasa 12000') + n.di('presenta'); ok('al entrar dice donde esta, solo por Internet', len(ISs(r)) == 1 and ISs(r)[0].startswith(CALL + '>APL2OY,TCPIP*:=4248') and not TX(r), r)
    ok('una vez', not ISs(n.di('presenta'))); r = n.di('baliza'); ok('la baliza va por los dos sitios', len(ISs(r)) == 1 and len(TX(r)) == 1, r)
    n.di('internet 0'); n.di('internet 1'); ok('si se cae y vuelve al momento no se repite', not ISs(n.di('presenta')))
    n.c('set igSoloInternet 1'); r = n.di('baliza'); ok('balizas solo por Internet', len(ISs(r)) == 1 and not TX(r), r)
    n.di('internet 0'); r = n.di('baliza'); ok('... pero si no hay red, por radio', not ISs(r) and len(TX(r)) == 1, r); n.di('internet 1')
    r = n.di('cable msg EA5Z hola'); ok('un mensaje del operador, por los dos', len(ISs(r)) == 1 and len(TX(r)) == 1, r)
    r = n.di('is EA5Z>APRS,TCPIP*,qAC,T2X:' + men(CALL, 'ack' + TX(r)[0].split('{')[1])); ok('y el acuse vale si llega por Internet', any('"acuse"' in x and 'true' in x for x in r), r)
    n.di('ocupado 1'); r = n.di('cable msg EA5Z dos'); ok('canal ocupado: el mensaje ya va por Internet', len(ISs(r)) == 1 and not TX(r) and any('code=0' in x or 'OK' in x for x in r), r); n.di('ocupado 0')
    n.c('set igSoloInternet 0'); n.c('mute'); r = n.di('baliza'); ok('en silencio sigue saliendo en el mapa, sin emitir', len(ISs(r)) == 1 and not TX(r), r); n.di('internet 0'); r = n.di('baliza'); ok('en silencio y sin red, nada', not ISs(r) + TX(r), r); n.c('unmute')
    n.di('internet 1'); n.c('set pathDigi RFONLY'); r = n.di('baliza'); ok('quien pone RFONLY no sube su baliza', not ISs(r) and len(TX(r)) == 1, r); n.cierra()

def t_baja():
    n = listo('baja'); I = 'EA5Z>APRS,TCPIP*,qAC,T2SPAIN:'
    ok('a quien no se oye, nada', not TX(n.di('is ' + I + men('EA1AAA-9', 'uno{1')) + n.di('pasa 5000')))
    n.di('rx EA1AAA-9>APLT00:>estoy'); r = n.di('is ' + I + men('EA1AAA-9', 'dos{2')) + n.di('pasa 9000')
    ok('a quien se oye, a la radio y sin gastar saltos', TX(r) == ['%s>APL2OY:}EA5Z>APRS,TCPIP,%s*:%s' % (CALL, CALL, men('EA1AAA-9', 'dos{2'))], r); ok('y no vuelve a Internet', not ISs(r))
    ok('el mismo dos veces, una', not TX(n.di('is ' + I + men('EA1AAA-9', 'dos{2')) + n.di('pasa 9000')))
    n.c('set pathDigi WIDE1-1'); n.di('rx EA1BBB-7>APLT00,EA2X-1*:>lejos'); r = n.di('is ' + I + men('EA1BBB-7', 'ma\u00f1ana{3')) + n.di('pasa 13000'); ok('a quien llega por un repetidor, con salto; y sin acentos', any('>APL2OY,WIDE1-1:}' in x and 'manana{3' in x for x in TX(r)), r)
    n.di('pasa 60000'); ok('telemetria ajena, TCPXX y NOGATE: no', not TX(n.di('is EA5Z>A,TCPIP*:' + men('EA1AAA-9', 'EQNS.0,1')) + n.di('is EA5Z>A,TCPXX*:' + men('EA1AAA-9', 'x')) + n.di('is EA5Z>A,NOGATE:' + men('EA1AAA-9', 'y')) + n.di('pasa 9000')))
    r = []; [r.extend(n.di('is ' + I + men('EA1AAA-9', 'm%d' % i))) for i in range(30)]; r += n.di('pasa 60000'); ok('una avalancha de 30 no ocupa el canal', 3 <= len(TX(r)) <= 13, len(TX(r)))
    n.di('pasa 200000'); n.di('ocupado 1'); r = n.di('is ' + I + men('EA1AAA-9', 'espera{9')) + n.di('pasa 8000'); n.di('ocupado 0'); r2 = n.di('pasa 15000'); ok('con el canal ocupado se reintenta', not TX(r) and len(TX(r2)) == 1, (r, r2))
    O1 = 'is EA5Z-1>APRS,TCPIP*:;REPE     *111111z4249.00N/14038.00Wrx'; ok('objetos: apagados de fabrica', not TX(n.di(O1) + n.di('pasa 9000'))); n.c('set igObjRf 1')
    n.di('pasa 30000'); r = n.di(O1) + n.di('pasa 9000') + n.di(O1) + n.di('pasa 9000'); ok('encendidos, uno cada 10 minutos', len(TX(r)) == 1, r)
    ok('posiciones sueltas, nunca', not TX(n.di('is EA5Z>APRS,TCPIP*:!4249.00N/14038.00W>x') + n.di('pasa 9000')))
    n.c('set igMsgRf 0'); ok('con los mensajes apagados, nada', not TX(n.di('is ' + I + men('EA1AAA-9', 'z1')) + n.di('pasa 9000'))); n.c('set igMsgRf 1')
    n.c('mute'); ok('en silencio, nada', not TX(n.di('is ' + I + men('EA1AAA-9', 'z2')) + n.di('pasa 9000'))); n.c('unmute')
    n.c('set igOidaMin 10'); n.di('pasa 700000'); ok('si hace rato que no se la oye, nada', not TX(n.di('is ' + I + men('EA1AAA-9', 'z3')) + n.di('pasa 9000')))
    for x in ('', ':', '>:', 'EA5Z>APRS', 'EA5Z>APRS::', 'EA5Z>APRS::EA1:x', '\x01\x02', 'x' * 500, 'EA5Z>APRS,TCPIP*::EA1AAA-9 :' + 'y' * 400): n.di('is ' + x)
    ok('con basura del servidor sigue vivo', 'PONG' in n.c('ping')); n.cierra()

def t_vecinos():
    n = listo('vec'); I = 'EA5Z>APRS,TCPIP*,qAC,T2X:'; n.di('rx EA1AAA-9>APLT00:>estoy')
    def tarda(k):
        t = 0 if TX(n.di('is ' + I + men('EA1AAA-9', 'n%d' % k))) else next((i for i in range(20) if TX(n.di('pasa 500'))), None); n.di('pasa 30000'); return t
    v = [tarda(k) for k in range(14)]; ok('cada mensaje espera un turno distinto', None not in v and len(set(v)) >= 3 and max(v) <= 17, v)
    n.di('ocupado 1'); O = 'rx EA3X-10>APLRG1:}EA5Z>APRS,TCPIP,EA3X-10*:'
    a = n.di('is ' + I + men('EA1AAA-9', 'uno{1')) + n.di(O + men('EA1AAA-9', 'uno{1')); n.di('ocupado 0'); ok('si otro iGate ya lo ha bajado, se calla', not TX(a + n.di('pasa 60000')))
    n.di('ocupado 1'); a = n.di('is ' + I + men('EA1AAA-9', 'uno{1')) + n.di(O + men('EA1AAA-9', 'uno{1')); n.di('ocupado 0'); ok('pero si lo repiten es que no llego: lo baja', len(TX(a + n.di('pasa 60000'))) == 1)
    n.di('ocupado 1'); a = n.di('is ' + I + men('EA1AAA-9', 'dos{2')) + n.di(O + men('EA1AAA-9', 'otro{3')); n.di('ocupado 0'); ok('si baja otra cosa, no se calla', len(TX(a + n.di('pasa 60000'))) == 1)
    n.di('is EA1AAA-9>APRS,TCPIP*,qAC,T2X:=4248.00N/14036.00W-yo'); ok('a quien tambien esta en Internet, nada', not TX(n.di('is ' + I + men('EA1AAA-9', 'tres{3')) + n.di('pasa 30000')))
    for _ in range(4): n.di('pasa 460000'); n.di('rx EA1AAA-9>APLT00:>sigo %d' % _)
    ok('a la media hora sin verla por alli, si', len(TX(n.di('is ' + I + men('EA1AAA-9', 'cuatro{4')) + n.di('pasa 30000'))) == 1)
    n.di('rx EA3X-10>APLRG1:>soy iGate'); n.di(O + men('EA1AAA-9', 'zz{8')); ok('a otro iGate tampoco', not TX(n.di('is ' + I + men('EA3X-10', 'cinco{5')) + n.di('pasa 30000')))
    n.c('set igObjRf 1'); n.di('pasa 200000'); [n.di('is EA5Z>APRS,TCPIP*:;OBJ%d     *111111z4249.00N/14038.00Wr' % k) for k in range(3)]; r = n.di('is ' + I + men('EA1AAA-9', 'prisa{6')) + n.di('pasa 60000')
    ok('los mensajes van delante de los objetos', len(TX(r)) >= 2 and 'prisa' in ''.join(TX(r)[:2]), r)
    n.c('set digiMode 1'); r = n.di('rx EA1BBB-7>APLT00,WIDE1-1,NOGATE:>a'); ok('NOGATE en la ruta: se repite y no sube', len(TX(r)) == 1 and not ISs(r), r)
    r = n.di('rx EA1BBB-7>APLT00,WIDE1-1:>viva NOGATE'); ok('NOGATE en el comentario no es nada', len(TX(r)) == 1 and len(ISs(r)) == 1, r); n.cierra()

def t_para_mi():
    n = listo('mio', remoteEnabled=1, managers='EA5Z', queriesEnabled=1); I = 'EA5Z>APRS,TCPIP*,qAC,T2X:'
    r = n.di('is ' + I + men(CALL, 'hola nodo{7')) + n.di('pasa 3000'); ok('acuse por Internet y nada por radio', ISs(r) == ['%s>APL2OY,TCPIP*:%s' % (CALL, men('EA5Z', 'ack7'))] and not TX(r), r); ok('y el mensaje se ensena', any('hola nodo' in x for x in r))
    r = n.di('is ' + I + men(CALL, '?IGATE?')) + n.di('pasa 3000'); ok('?IGATE? contesta como va, por Internet', any('IGATE FAKE' in x for x in ISs(r)) and not TX(r), r)
    r = n.di('is ' + I + men(CALL, 'status')) + n.di('pasa 12000'); ok('status de un gestor', any('IG:ok' in x for x in ISs(r)) and not TX(r), r)
    r = n.di('is ' + I + men(CALL, 'set mode 1')) + n.di('pasa 12000'); ok('una orden sin firmar no cambia nada', n.j()['mode'] == 0)
    r = n.di('rx EA5Z>APRS:' + men(CALL, 'ahora por radio{8')) + n.di('pasa 3000'); ok('si el mismo escribe por radio, por radio', any('ack8' in x for x in TX(r)) and not ISs(r), r)
    r = n.di('is ' + I + men(CALL, 'x{9')) + n.di('rx EA3X>A:}EA5Z>APRS,TCPIP,EA3X*:' + men(CALL, 'x{9')) + n.di('pasa 3000'); ok('por Internet y por otro iGate: se atiende una vez', len(ISs(r)) == 1 and not TX(r), r)
    r = n.di('rx EA3X>A:}EA6Q>APRS,TCPIP,EA3X*:' + men(CALL, 'y{1')); ok('si lo trae otro iGate, se contesta por Internet', any('ack1' in x for x in ISs(r)) and not TX(r), r)
    n.di('internet 0'); r = n.di('rx EA3X>A:}EA6Q>APRS,TCPIP,EA3X*:' + men(CALL, 'y{2')); ok('sin red, por radio como siempre', any('ack2' in x for x in TX(r)), r); n.di('internet 1')
    # orden firmada: la firma otro nodo y llega por Internet
    K = 'abcde-fghij-klmno-pqrst'; m = Nodo('jefe'); m.c('set callsign EA5Z'); m.c('clave ' + K); n.c('clave ' + K)
    o = [x for x in TX(m.di('cable remoto %s set igMsgRf 0' % CALL)) if CALL in x]; ok('el otro nodo la firma', len(o) == 1, o)
    if o: r = n.di('is EA5Z>APL2OY,TCPIP*,qAC,T2X:' + o[0].split(':', 1)[1]) + n.di('pasa 9000'); ok('y por Internet se obedece y se contesta', n.j()['igMsgRf'] is False and ISs(r) and not TX(r), r)
    o = [x for x in TX(m.di('cable remoto %s set wifiPass otraclave' % CALL)) if CALL in x]
    if o: r = n.di('is EA5Z>APL2OY,TCPIP*,qAC,T2X:' + o[0].split(':', 1)[1]) + n.di('pasa 9000'); ok('la clave de la WiFi, ni firmando', any('ERR' in x for x in ISs(r)), r)
    m.cierra(); n.cierra()

def t_respaldo():
    n = listo('resp'); P1 = 'rx EA1AAA-9>APLT00,WIDE1-1:>'
    ok('con red no repite', not TX(n.di(P1 + '1'))); n.di('internet 0'); ok('recien caida tampoco', not TX(n.di(P1 + '2')))
    n.di('pasa 125000'); r = n.di(P1 + '3'); ok('a los 2 minutos sin red, repetidor', TX(r) == ['EA1AAA-9>APLT00,%s*:>3' % CALL], r)
    n.di('internet 1'); ok('al volver la red lo deja', not TX(n.di(P1 + '4'))); n.c('set igRespaldo 0'); n.di('internet 0'); n.di('pasa 125000'); ok('y se puede apagar', not TX(n.di(P1 + '5')))
    n.c('set igateOn 0'); n.di('pasa 300000'); n.c('set igRespaldo 1'); ok('sin iGate, nada de esto', not TX(n.di(P1 + '6')) and 'IG:' not in n.c('status')); n.cierra()

# --- la conexion de verdad ---
class Servidor:
    def __init__(s, saluda='verified'):
        s.s = socket.socket(); s.s.bind(('127.0.0.1', 0)); s.s.listen(5); s.puerto = s.s.getsockname()[1]
        s.saluda = saluda; s.rec = []; s.cs = []; s.horas = []; s.calla = s.pausa = False; threading.Thread(target=s.va, daemon=True).start()
    def va(s):
        while True:
            try: c, _ = s.s.accept()
            except OSError: return
            s.cs.append(c); s.horas.append(time.time()); threading.Thread(target=s.uno, args=(c,), daemon=True).start()
    def uno(s, c):
        try:
            c.sendall(b'# aprsc simulado\r\n'); b = b''
            threading.Thread(target=s.late, args=(c,), daemon=True).start()
            while True:
                d = c.recv(4096)
                if not d: return
                b += d
                while b'\n' in b:
                    l, b = b.split(b'\n', 1); s.rec.append(l)
                    if l.startswith(b'user ') and s.saluda: c.sendall(('# logresp X %s, server FAKE\r\n' % s.saluda).encode() if 'full' not in s.saluda else b'# Port full\r\n')
        except OSError: pass
    def late(s, c):
        try:
            while not s.calla: time.sleep(.3); s.pausa or c.sendall(b'# latido\r\n')
        except OSError: pass
    def envia(s, d): s.cs[-1].sendall(d)
    def corta(s):
        for c in s.cs:
            try: c.shutdown(2); c.close()
            except OSError: pass
class Red(P):
    def __init__(s, puerto, *o):
        super().__init__(E['red'], str(puerto)); s.log = []
        for x in o or ('red1 CASA', 'clave1 clavebuena', 'pon 1'): s.di(x)
    def e(s):
        r = s.di('estado'); s.log += r; return next(x for x in r if x.startswith('ESTADO'))[7:].split('|')
    def hasta(s, f, seg=12):
        t = time.time()
        while time.time() - t < seg:
            x = s.e()
            if f(x): return x
            time.sleep(.05)
        return None
    def cierra(s): s.p.kill(); s.p.wait()
LISTO = lambda x: x[0] == '4'
def r_normal():
    v = Servidor(); r = Red(v.puerto); x = r.hasta(LISTO); ok('red: entra en la WiFi y en el servidor', x and x[1:3] == ['CASA', 'FAKE'], x)
    ok('red: el saludo', v.rec and v.rec[0] == b'user N0CALL-1 pass 13023 vers KachoSystem b0 filter m/10\r', v.rec); ok('red: se presenta en el router con su nombre', any('kacho-N0CALL-1' in y for y in r.log), r.log)
    [r.di('manda EA1A>X:>%d' % i) for i in range(20)]; time.sleep(1); ok('red: 20 seguidos llegan enteros y en orden', v.rec[1:] == [b'EA1A>X:>%d\r' % i for i in range(20)], v.rec)
    v.pausa = True; v.envia(b'EA5Z>A:>par'); time.sleep(.2); v.envia(b'tido\r\nEA5Z>A:>dos\nEA5Z>A:>' + b'x' * 700 + b'\r\nEA5Z>A:>tres\r\n'); time.sleep(.6); x = r.di('lee'); ok('red: lineas partidas, juntas, sin \\r y demasiado largas', x == ['BAJA EA5Z>A:>partido', 'BAJA EA5Z>A:>dos', 'BAJA EA5Z>A:>tres'], x); v.pausa = False
    v.envia(b''.join(b'EA5Z>A:>%d\r\n' % i for i in range(500))); time.sleep(1); k = len(r.di('lee')); ok('red: una inundacion no llena la memoria', 0 < k <= 24, k)
    v.corta(); x = r.hasta(lambda y: y[0] != '4'); ok('red: se entera de que le han colgado', x, x); ok('red: sin servidor no acepta nada', r.di('manda EA1A>X:>viejo') == ['0'])
    x = r.hasta(lambda y: LISTO(y) and y[4] == '2'); ok('red: y vuelve a entrar sola', x, x); time.sleep(.3); ok('red: sin soltar lo viejo', not any(b'viejo' in y for y in v.rec))
    r.di('caida 1'); x = r.hasta(lambda y: y[0] == '1'); ok('red: si se cae la WiFi lo dice', x, x); time.sleep(.5); r.di('caida 0'); x = r.hasta(LISTO); ok('red: y vuelve al volver la WiFi', x, x)
    r.di('pon 0'); x = r.hasta(lambda y: y[0] == '0'); ok('red: apagar el iGate cuelga', x, x); r.cierra()
def r_rechazo():
    v = Servidor('unverified'); r = Red(v.puerto); x = r.hasta(lambda y: y[0] == '5'); ok('red: passcode rechazado', x and 'passcode' in x[3], x); time.sleep(3); ok('red: y no insiste', len(v.cs) == 1, len(v.cs))
    v.saluda = 'verified'; r.di('pon 1'); ok('red: si se corrige, entra', r.hasta(LISTO)); r.cierra()
def r_lleno():
    v = Servidor('full'); r = Red(v.puerto); time.sleep(4); d = [b_ - a_ for a_, b_ in zip(v.horas, v.horas[1:])]; ok('red: servidor lleno: cada vez espera mas', 3 <= len(v.cs) <= 9 and d[-1] > d[0] * 2, d); r.cierra()
def r_mudo():
    v = Servidor(''); r = Red(v.puerto); time.sleep(1.6); ok('red: si no dice si nos admite, se prueba otra vez', len(v.cs) >= 2, len(v.cs)); r.cierra()
    v = Servidor(); r = Red(v.puerto); r.hasta(LISTO); v.calla = True; x = r.hasta(lambda y: y[4] == '2' or 'callado' in y[3], 8); ok('red: un servidor que se calla sin colgar se deja', x, x); r.cierra()
def r_wifi():
    v = Servidor(); r = Red(v.puerto, 'red1 CASA', 'clave1 malaclave', 'pon 1'); x = r.hasta(lambda y: 'mala' in y[3]); ok('red: clave de la WiFi mala, lo dice', x, x); r.di('clave1 clavebuena'); r.di('pon 1'); ok('red: y al corregirla entra', r.hasta(LISTO)); r.cierra()
    r = Red(v.puerto, 'red1 FUERA', 'red2 CASA', 'clave2 clavebuena', 'pon 1'); x = r.hasta(LISTO); ok('red: si la primera no esta, la segunda', x and x[1] == 'CASA', x); r.cierra()
    r = Red(v.puerto, 'red2 CASA', 'clave2 clavebuena', 'pon 1'); ok('red: solo la segunda puesta tambien vale', r.hasta(LISTO)); r.cierra()
    r = Red(1); x = r.hasta(lambda y: 'no contesta' in y[3], 15); ok('red: hay WiFi pero no servidor', x, x); r.cierra()

G = [t_nucleo, t_ajustes, t_sube, t_propio, t_baja, t_vecinos, t_para_mi, t_respaldo, r_normal, r_rechazo, r_lleno, r_mudo, r_wifi]
with cf.ThreadPoolExecutor(6) as ex:
    for f, g in [(ex.submit(g), g) for g in G]:
        try: f.result()
        except Exception as e: ok(g.__name__ + ' se ha roto', False, repr(e))
print('\n%d bien, %d mal' % (bien, mal)); sys.stdout.flush(); os._exit(1 if mal else 0)
