# web_incrustada.py — mete web/index.html, comprimida, dentro del programa de las placas con WiFi.
# Deja en la carpeta de compilacion la pagina comprimida y una cabecera con su ruta y su marca:
# si la pagina no cambia, no se vuelve a compilar nada.
import gzip
import hashlib
import os


def prepara(pagina, fuera):
    with open(pagina, "rb") as f:
        # En un git de Windows los finales de linea cambian; asi sale siempre lo mismo.
        datos = f.read().replace(b"\r\n", b"\n")
    gz = gzip.compress(datos, 9, mtime=0)
    marca = hashlib.sha256(gz).hexdigest()[:16]
    os.makedirs(fuera, exist_ok=True)
    ruta = os.path.join(fuera, "pagina_%s.gz" % marca)
    cab = '#pragma once\n#define PAGINA_WEB_MARCA "%s"\n#define PAGINA_WEB_FICHERO "%s"\n' % (
        marca, os.path.abspath(ruta).replace("\\", "/"))
    for nombre, b in ((ruta, gz), (os.path.join(fuera, "pagina_web_datos.h"), cab.encode())):
        if not os.path.exists(nombre) or open(nombre, "rb").read() != b:
            with open(nombre, "wb") as f:
                f.write(b)
    return len(gz)


try:
    Import("env")   # noqa: F821 — dentro de PlatformIO
except NameError:
    env = None
if env is not None:
    carpeta = os.path.join(env.subst("$BUILD_DIR"), "pagina")
    n = prepara(os.path.join(env.subst("$PROJECT_DIR"), "web", "index.html"), carpeta)
    env.Append(CPPPATH=[carpeta])
    print("Pagina de configuracion dentro del programa: %d KB" % (n // 1024))
