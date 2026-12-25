# -*- coding: utf-8 -*-
"""Placas ESP32 en el PC: la radio SX1278, el dormir y la memoria. No toca ningun aparato.
    python tools/prueba_remoto/prueba_esp32.py --zig RUTA\\zig.exe [--obra CARPETA]"""
import argparse, glob, os, subprocess, sys, tempfile
AQUI = os.path.dirname(os.path.abspath(__file__)); SRC = os.path.join(AQUI, '../../src')
a = argparse.ArgumentParser(); a.add_argument('--zig', required=True); a.add_argument('--obra'); a = a.parse_args()
O = a.obra or os.path.join(tempfile.gettempdir(), 'prueba_esp32'); os.makedirs(O, exist_ok=True)
FL = ['-std=gnu++17', '-Wall', '-Wno-unused-function', '-DBLE_FUERA=1', '-DPLACA_ESP32=1', '-DARDUINOJSON_ENABLE_ARDUINO_STRING=1', '-include', 'Arduino.h', '-I' + AQUI + '/radio', '-I' + AQUI + '/esp32', '-I' + AQUI, '-I' + SRC]
FL += ['-I' + x for x in glob.glob(os.path.join(AQUI, '../../.pio/libdeps/*/ArduinoJson/src'))[:1]]
ps = []
for nom, placa, fs in (('sx1278', 'PLACA_TBEAM', [SRC + '/radio.cpp', AQUI + '/radio/prueba_radio.cpp']),
                       ('placa', 'PLACA_LORA32_V21', [SRC + '/nvm_esp32.cpp', AQUI + '/esp32/prueba_esp32.cpp'])):
    exe = os.path.join(O, nom + '.exe')
    ps.append((nom, exe, subprocess.Popen([a.zig, 'c++'] + FL + ['-D' + placa] + fs + ['-o', exe], stderr=subprocess.PIPE, text=True, encoding='utf-8', errors='replace')))
mal = 0
for nom, exe, p in ps:
    e = p.communicate()[1]
    if p.returncode: print(nom, 'NO COMPILA\n' + e[-3000:]); mal += 1; continue
    r = subprocess.run([exe], capture_output=True, text=True, errors='replace'); print('==', nom); print(r.stdout); mal += r.returncode != 0
sys.exit(1 if mal else 0)
