# Un solo fichero para grabar en 0x0 (arranque + particiones + programa).
# La configuracion guardada (0x310000) queda fuera: actualizar no la borra.
Import("env")
import os


def une(source, target, env):
    b = env.subst("$BUILD_DIR")
    fuera = os.path.join(b, "firmware_completo.bin")
    partes = []
    for dire, f in env.get("FLASH_EXTRA_IMAGES", []):
        partes += [env.subst(str(dire)), '"%s"' % env.subst(str(f))]
    partes += [env.subst("$ESP32_APP_OFFSET"), '"%s"' % os.path.join(b, env.subst("${PROGNAME}.bin"))]
    chip = env.BoardConfig().get("build.mcu", "esp32")
    return env.Execute(
        '"$PYTHONEXE" "%s" --chip %s merge_bin -o "%s" --flash_mode keep --flash_freq keep --flash_size keep %s'
        % (os.path.join(env.PioPlatform().get_package_dir("tool-esptoolpy") or "", "esptool.py"), chip, fuera, " ".join(partes)))


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", une)
