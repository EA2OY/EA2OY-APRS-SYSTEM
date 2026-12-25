# -*- coding: utf-8 -*-
"""Configurar por WiFi, en el PC: el servidor, el protocolo y las reglas de la red propia son los del
firmware; la radio y la WiFi son de mentira. No sale de este ordenador ni toca ningun aparato.
    python tools/prueba_remoto/prueba_web.py ZIG [OBRA]"""
import gzip, hashlib, hmac, http.client, json, os, re, socket, struct, subprocess, sys, tempfile, threading, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from web_banco import compila
PU = 8097; MIN = 400   # un "minuto" dura 0,4 s
OBRA = sys.argv[2] if len(sys.argv) > 2 else tempfile.gettempdir(); EXE = compila(sys.argv[1], OBRA, PU, MIN)
PROPIA, CASA = '127.0.0.1', '127.0.1.1'
bien = mal = 0
def ok(q, c, x=''):
    global bien, mal; bien += bool(c); mal += not c
    print(('  bien   ' if c else '  FALLO  ') + q + ('' if c else '   -> ' + str(x)[:500]), flush=True)
class Nodo:
    def __init__(s, nuevo=True):
        s.f = os.path.join(os.path.dirname(EXE), 'nodo.bin')
        if nuevo and os.path.exists(s.f): os.remove(s.f)
        s.l = []; s.p = subprocess.Popen([EXE, s.f], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, encoding='utf-8', errors='replace')
        threading.Thread(target=s.lee, daemon=True).start()
    def lee(s):
        for x in s.p.stdout: s.l.append(x.rstrip('\n'))
    def di(s, o, t=5):
        n = len(s.l); s.p.stdin.write(o + '\n'); s.p.stdin.flush(); f = time.time() + t
        while time.time() < f:
            r = s.l[n:]
            if '.' in r: return '\n'.join(r[:r.index('.')])
            time.sleep(.01)
        raise RuntimeError('no contesta a ' + o)
    def hasta(s, re_, t=12, n=0):
        f = time.time() + t
        while time.time() < f:
            for x in s.l[n:]:
                if re.search(re_, x): return x
            time.sleep(.02)
        return None
    def fin(s): s.p.stdin.close(); s.p.wait(5)
def pide(m, ruta, cuerpo=None, llave='', ip=PROPIA, cab=None, t=20):
    c = http.client.HTTPConnection(ip, PU, timeout=t); h = {'X-Llave': llave, **(cab or {})}
    try:
        c.request(m, ruta, cuerpo, h); r = c.getresponse(); d = r.read()
        return r.status, {k.lower(): v for k, v in r.getheaders()}, d
    except Exception as e: return 0, {}, repr(e).encode()
    finally: c.close()
def entra(ip=PROPIA, clave=None, cab=None):
    q = json.loads(pide('GET', '/api/reto', ip=ip, cab=cab)[2])
    b = '' if clave is None else q['reto'] + ' ' + hmac.new(clave.encode(), q['reto'].encode(), hashlib.sha256).hexdigest()
    s, _, d = pide('POST', '/api/entra', b, ip=ip, cab=cab); j = json.loads(d or b'{}')
    return s, j.get('llave', ''), j
def lee_json(l):
    try: return json.loads(l or '{}')
    except ValueError as e: ok('cada respuesta es una linea entera', False, (str(e), l[max(0, getattr(e, 'pos', 0) - 60):][:200], len(l))); return {}
class Pag:   # lo que hace la pagina: ordenar por un lado y recoger por otro
    def __init__(s, llave, ip=PROPIA): s.k, s.ip, s.b = llave, ip, ''; s.d = pide('GET', '/api/sale', llave=s.k, ip=ip)[1]['x-hasta']
    def orden(s, o): return pide('POST', '/api/orden', o if isinstance(o, str) else json.dumps(o), s.k, s.ip)[0]
    def linea(s, cond, t=8):
        f = time.time() + t
        while time.time() < f:
            while '\n' in s.b:
                l, s.b = s.b.split('\n', 1)
                if cond(l): return l
            c, h, d = pide('GET', '/api/sale?desde=' + s.d, llave=s.k, ip=s.ip)
            if c != 200: return None
            s.d = h['x-hasta']; s.b += d.decode()
        return None
    def js(s, o, k, t=8): s.orden(o); l = s.linea(lambda l: l.startswith('{') and ('"%s"' % k) in l, t); return lee_json(l)

n = Nodo(); x = n.hasta(r'^WIFI propia')
ok('sin estrenar crea su red sola', x and x.split()[2] == 'Kacho-ABCD', n.l); CL = x.split()[3]
ok('la clave tiene 10 letras o cifras que no se confunden', re.fullmatch('[a-hjkmnp-z2-9]{10}', CL), CL)
ok('y la pantalla la ensena', n.hasta('PANTALLA wifi') and CL in n.di('pantalla') and 'Kacho-ABCD' in n.di('pantalla'), n.di('pantalla'))
time.sleep(.5)
s, h, d = pide('GET', '/'); pag = gzip.decompress(d)
ok('sirve la pagina entera', s == 200 and b'const Wifi' in pag and pag.rstrip().endswith(b'</html>'), s)
ok('si ya la tiene no se la vuelve a mandar', pide('GET', '/', cab={'If-None-Match': h['etag']})[0] == 304)
for u in ('/generate_204', '/hotspot-detect.html', '/connecttest.txt'):
    s, h, _ = pide('GET', u, cab={'Host': 'connectivitycheck.gstatic.com'}); ok('portal del movil ' + u, s == 302 and h['location'] == 'http://127.0.0.1:%d/' % PU, (s, h))
def dns(tipo, ip='127.0.0.1'):
    u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); u.settimeout(1); q = struct.pack('>6H', 77, 0x100, 1, 0, 0, 0) + b'\x03www\x06google\x03com\0' + struct.pack('>2H', tipo, 1)
    try: u.sendto(q, (ip, PU + 1)); return u.recv(500)
    except OSError as e: return repr(e).encode()
r = dns(1); ok('a cualquier nombre contesta con su direccion', r[-4:] == bytes([127, 0, 0, 1]) and r[:2] == b'\0\x4d' and r[7] == 1, r)
r = dns(28); ok('y de IPv6 dice que no hay', len(r) == 32 and r[7] == 0, r)

ok('sin entrar no se puede ordenar', pide('POST', '/api/orden', 'reboot confirm')[0] == 401)
ok('ni leer', pide('GET', '/api/sale')[0] == 401)
s, k, _ = entra(); ok('por la red propia se entra sin repetir la clave', s == 200 and len(k) == 32)
ok('por ella, con otro nombre de sitio, no', entra(cab={'Host': 'malo.example'})[0] == 403)
ok('por la WiFi de casa sin clave, no', entra(CASA)[0] == 403)
ok('con otra clave, tampoco', entra(CASA, 'otraclave1')[0] == 403)
s, k2, _ = entra(CASA, CL); ok('con la buena, si', s == 200, s)
q = json.loads(pide('GET', '/api/reto', ip=CASA)[2])['reto']; f = q + ' ' + hmac.new(CL.encode(), q.encode(), hashlib.sha256).hexdigest()
ok('una firma no vale dos veces', [pide('POST', '/api/entra', f, ip=CASA)[0] for _ in 'ab'] == [200, 403])
for _ in range(4): s = entra(CASA, 'malamala1')[0]
s, _, j = entra(CASA, CL); ok('a los cinco fallos seguidos hay que esperar', s == 429 and j['espera'] > 20, (s, j))
ok('quien ya estaba dentro sigue dentro', pide('GET', '/api/sale', llave=k)[0] == 200)

p = Pag(k); r = p.js({'cmd': 'get'}, 'config'); c = r.get('config', {})
ok('la pagina lee los ajustes', c.get('webModo') == 1 and c.get('callsign', '').startswith('N'), r)
ok('sin ensenar la clave', c.get('webClave') == '' and c.get('webClavePuesta') is True and CL not in json.dumps(r))
r = p.js({'cmd': 'status'}, 'status')['status']; ok('el estado dice por donde se habla', r['ble']['canal'] == 'wifi' and r['web']['propia'] and r['web']['redPropia'] == 'Kacho-ABCD', r)
p.orden('wifi'); l = p.linea(lambda l: 'WIFI' in l); ok('la orden wifi no da la clave por el aire', l and CL not in l, l)
ok('por el cable si', CL in n.di('cable wifi'), n.di('cable wifi')); ok('por radio no', CL not in n.di('radio wifi'))
p.orden('wipe confirm'); l = p.linea(lambda l: 'ERR' in l); ok('el borrado total, solo por el cable', l, l)
p.orden({'cmd': 'dfu'}); l = p.linea(lambda l: 'cable' in l); ok('y el modo grabacion tambien', l, l)
ok('dos ordenes en una, no', p.orden('ping\nreboot confirm') == 400)
gordo = {**c, 'callsign': 'X0XXX-10', 'comment': 'prueba', 'wifiSsid': 'CASA', 'wifiPass': 'clavemala', 'igateOn': True, 'aprsPasscode': '11146', 'aprsServer': '127.0.0.1', 'aprsPort': 9}
o = json.dumps({'cmd': 'set', 'config': gordo}); ok('una configuracion entera cabe (%d letras)' % len(o), len(o) > 1500)
r = p.js(o, 'config'); ok('y se guarda', r.get('persisted') and r['config']['callsign'] == 'X0XXX-10', r)
def web(): return p.js({'cmd': 'status'}, 'status').get('status', {}).get('web', {})
def espera(f, t=8):
    fin = time.time() + t
    while time.time() < fin:
        if f(): return True
        time.sleep(.1)
    return False
ok('la pagina dice que la clave de la WiFi es mala', espera(lambda: 'clave' in web().get('motivo', '')), web())
p.js({'cmd': 'set', 'config': {'wifiPass': 'clavebuena'}}, 'config')
ok('se corrige sin salir, y entra en la de casa', espera(lambda: web().get('ip') == '192.168.1.50'), web()); ok('con la red propia aun puesta', web().get('propia'))
ok('se le encuentra por su nombre', n.hasta('MDNS kacho-X0XXX-10'))

ok('por radio no se dice cual es la WiFi de casa', 'CASA' in n.di('cable wifi') and 'CASA' not in n.di('radio wifi') and '192.' not in n.di('radio wifi'), n.di('radio wifi'))
n.di('para'); t = time.time(); s = pide('GET', '/')[0]; ok('con la radio transmitiendo la pagina se abre igual', s == 200 and time.time() - t < 2, time.time() - t)
ss = [p.orden('ping') for _ in range(16)]; ok('y si se acumulan ordenes lo dice', ss.count(200) == 12 and ss[-1] == 503, ss); n.di('sigue')
time.sleep(1)
SIGUE = True   # la pagina abierta en el movil, preguntando
def abierta():
    otra = entra()[1]
    while SIGUE: pide('GET', '/api/sale', llave=otra); time.sleep(.2)
hilo = threading.Thread(target=abierta, daemon=True); hilo.start()
p = Pag(k); threading.Thread(target=lambda: n.di('chorro', 30), daemon=True).start(); L = []; p.linea(lambda l: L.append(l) or l == 'FIN', 25)
ii = [int(l[:5]) for l in L if re.match(r'\d{5}x', l)]; ok('una respuesta de 150 KB llega entera y en orden', ii == list(range(1500)), (len(ii), L[-1:]))
time.sleep(.3); p = Pag(k); t = time.time(); n.di('chorro', 10); ok('si la pagina se va a medias, el nodo no se queda esperando', time.time() - t < 3, time.time() - t)
s, h, d = pide('GET', '/api/sale?desde=' + p.d, llave=k); ok('y se le avisa de que se ha perdido un trozo', h.get('x-perdido') == '1', h)

def crudo(b, ip=PROPIA, t=3):
    z = socket.create_connection((ip, PU)); z.settimeout(t)
    try: z.sendall(b); return z.recv(300)
    except OSError as e: return repr(e).encode()
    finally: z.close()
ok('una cabecera sin fin se corta', crudo(b'GET / HTTP/1.1\r\n' + b'A' * 9000)[:4] != b'HTTP')
ok('un cuerpo enorme sin haber entrado, tambien', crudo(b'POST /api/orden HTTP/1.1\r\nContent-Length: 99999999\r\n\r\n' + b'x' * 5000)[:4] != b'HTTP')
for b in (b'\r\n\r\n', b'GET\r\n\r\n', b' \r\n\r\n', b'GET / HTTP/1.1\r\nContent-Length: -1\r\n\r\n', b'POST /api/entra HTTP/1.1\r\nContent-Length: 97\r\n\r\n' + b'\0' * 97, bytes(range(256)) * 8 + b'\r\n\r\n'): crudo(b, t=.3)
ok('con peticiones rotas sigue en pie', pide('GET', '/')[0] == 200)
z = [socket.create_connection((PROPIA, PU)) for _ in range(9)]; t = time.time(); s = pide('GET', '/api/reto')[0]; ok('conexiones abiertas sin decir nada no la tapan', s == 200 and time.time() - t < 2, (s, time.time() - t)); [x.close() for x in z]

p = Pag(k); m = len(n.l); r = p.js({'cmd': 'set', 'config': {'webClave': 'mi-clave-larga-22'}}, 'config'); ok('se puede poner otra clave', r.get('persisted'), r)
ok('la red propia cambia, pero despues de contestar', n.hasta('WIFI propia Kacho-ABCD mi-clave-larga-22', 6, m)); ok('y hay que volver a entrar', pide('GET', '/api/sale', llave=k)[0] == 401)
time.sleep(1); ok('la vieja ya no vale', n.di('cable wifi').count(CL) == 0)
for c, q in (('corta', 'corta'), ('con espacio', 'con espacio'), ('x' * 33, 'larga')): ok('clave no admitida: ' + q, 'ERR' in n.di('cable set webClave ' + c))
SIGUE = False; hilo.join(); m = len(n.l); ok('sin nadie, y con la de casa, la propia se apaga sola', n.hasta('WIFI propia fuera', 15, m), n.l[-3:])
ok('la pagina sigue abierta en la WiFi de casa', pide('GET', '/', ip=CASA)[0] == 200); ok('y el nodo ya no tiene red propia', re.search('modo [01] ', n.di('modo')), n.di('modo'))
ok('sin red propia nadie entra sin clave', entra()[0] in (403, 429)); m = len(n.l); n.di('caida 1')
ok('si falla la de casa un rato, vuelve la propia', n.hasta('WIFI propia Kacho', 12, m)); time.sleep(3.5 * MIN / 1000 * 4)
ok('y no se apaga mientras falle', 'WIFI propia fuera' not in n.l[m:]); n.di('caida 0'); ok('al volver la de casa, se apaga', n.hasta('WIFI propia fuera', 25, m), n.l[-4:])
m = len(n.l); n.di('cable wifi on'); ok('se enciende con una orden', n.hasta('WIFI propia Kacho', 5, m)); m = len(n.l); n.di('radio wifi off'); ok('y se apaga (tambien por radio)', n.hasta('WIFI propia fuera', 14, m))
s, k, j = entra(CASA, 'mi-clave-larga-22'); time.sleep(0)
if s == 429: time.sleep(j['espera']); s, k, j = entra(CASA, 'mi-clave-larga-22')
p = Pag(k, CASA); m = len(n.l); r = p.js({'cmd': 'factory_reset'}, 'config'); ok('de fabrica conserva la clave y el indicativo', r['config']['webClavePuesta'] and r['config']['callsign'] == 'X0XXX-10', r)
ok('quien se quedaba sin camino encuentra la red propia', n.hasta('WIFI propia Kacho-ABCD mi-clave-larga-22', 14, m), n.l[m:])
n.fin(); n = Nodo(False); time.sleep(4); ok('con indicativo no se enciende sola al arrancar', not n.hasta('WIFI propia', .1), n.l)
ok('y la clave sigue siendo la misma', 'mi-clave-larga-22' in n.di('cable wifi'), n.di('cable wifi'))
m = len(n.l); n.di('cable set webModo 0'); ok('apagado en los ajustes no se enciende ni a mano', 'ERR' in n.di('cable wifi on')); ok('ni hay puerta', pide('GET', '/', t=1)[0] == 0)
m = len(n.l); n.di('cable set webModo 2'); n.di('cable set wifiSsid CASA'); n.di('cable set wifiPass clavebuena'); ok('siempre en casa: entra sin ser iGate', n.hasta('MDNS', 8, m) and espera(lambda: pide('GET', '/', ip=CASA)[0] == 200), n.l[m:])
n.fin(); print('%d bien, %d mal' % (bien, mal)); sys.exit(mal > 0)
