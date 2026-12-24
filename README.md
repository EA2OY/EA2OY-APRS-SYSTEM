<div align="center">

<img src="docs/img/banner.gif" alt="Kacho System: tu sitio en el mapa, sin cobertura. Pantallas del nodo: estado, guiado por tracks, estaciones oídas, tiempo y posición" width="100%">

# Kacho System · firmware APRS por LoRa en 433 MHz

**Repetidor y rastreador APRS para placas Faketec y LilyGO T-Echo. Sin internet, sin cuotas y sin cobertura de móvil.**

Repite lo que oye, publica dónde estás y aguanta solo en el monte.

[![Descargar el firmware b164](https://img.shields.io/badge/Firmware%20b164-Descargar-32d77b?style=for-the-badge&logo=github&logoColor=white)](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/flasher.html)
[![Configurador web](https://img.shields.io/badge/Configurador-Abrir-1fa0b8?style=for-the-badge&logo=googlechrome&logoColor=white)](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/)
[![Manual de usuario](https://img.shields.io/badge/Manual-PDF-f0a63a?style=for-the-badge&logo=readthedocs&logoColor=white)](assets/Manual_Kacho_System.pdf)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-Invítame%20a%20un%20café-ff5e5b?style=for-the-badge&logo=kofi&logoColor=white)](https://ko-fi.com/ea2oy)

[![Estado: alpha](https://img.shields.io/badge/estado-alpha-c0392b)](#-estado)
[![Placa: nRF52840 + SX1262](https://img.shields.io/badge/placa-nRF52840%20·%20SX1262-555)](#-es-para-mi-placa)
[![Red: LoRa APRS 433,775 MHz](https://img.shields.io/badge/red-LoRa%20APRS%20433%2C775%20MHz-2ea44f)](#-ficha-técnica)
[![Licencia GPL v3](https://img.shields.io/badge/licencia-GPL%20v3-blue)](LICENSE)

[Pantallas](#-así-se-ve) · [Qué hace](#-qué-hace) · [Resiliencia](#%EF%B8%8F-aguanta-solo-en-el-monte) · [Control remoto](#%EF%B8%8F-control-remoto-por-radio) · [¿Es para mi placa?](#-es-para-mi-placa) · [Instalar](#-instalar) · [Guiado](#-guiado-y-vuelta-a-casa-t-echo) · [App Android](#-la-app-android) · [Manuales](#-manuales) · [English](#-english)

</div>

> [!WARNING]
> **Es una versión alpha.** Está probada en el aire con la Faketec + HT-RA62, el T-Echo y el T-Echo Plus. La Faketec con el módulo E22P compila, pero está sin probar: mira [cómo va cada una](#-es-para-mi-placa).
> Hace falta **licencia de radioaficionado**, y **no transmitas nunca sin antena**.

Con APRS mandas tu posición, el tiempo que hace o un mensaje por radio, y sale en mapas como [aprs.fi](https://aprs.fi). **Kacho System** convierte una placa pequeña y barata en un nodo de esa red. Déjalo en un tejado con un panel solar y repetirá a los demás. Mételo en la mochila y dirá por dónde vas.

**No es un iGate:** estas placas no tienen wifi. El nodo habla solo por radio, y para salir en los mapas tiene que oírlo algún iGate, directamente o a través de un repetidor.

## 📺 Así se ve

<table>
<tr>
<td width="25%" valign="top"><img src="docs/img/estado.png" alt="Pantalla de estado: indicativo, posición, velocidad, tiempo y batería" width="100%"><br><b>Estado</b><br>Indicativo, posición, tiempo y batería.</td>
<td width="25%" valign="top"><img src="docs/img/guia_entera.png" alt="Pantalla de guiado con la ruta entera, el desvío y lo que falta" width="100%"><br><b>Guiado</b><br>La ruta, cuánto te desvías y cuánto te falta.</td>
<td width="25%" valign="top"><img src="docs/img/recibidas.png" alt="Lista de las últimas estaciones recibidas con su señal" width="100%"><br><b>Últimas recibidas</b><br>A quién oyes y con qué señal.</td>
<td width="25%" valign="top"><img src="docs/img/sensores.png" alt="Temperatura, humedad y presión" width="100%"><br><b>Sensores</b><br>Temperatura, humedad y presión.</td>
</tr>
</table>

<img src="docs/img/mapa.png" alt="Configurador web con un paseo dibujado en el mapa" width="100%">

<div align="center"><b>El paseo, en el configurador web.</b> El nodo guarda por dónde ha pasado y te lo llevas en GPX, KML o CSV.</div>

<details>
<summary><b>Más pantallas</b></summary>

<br>

<table>
<tr>
<td width="25%" align="center"><img src="docs/img/gps.png" alt="Pantalla del GPS" width="100%"><br>GPS</td>
<td width="25%" align="center"><img src="docs/img/radio.png" alt="Pantalla de la radio" width="100%"><br>Radio</td>
<td width="25%" align="center"><img src="docs/img/menu.png" alt="Menú del T-Echo" width="100%"><br>Menú</td>
<td width="25%" align="center"><img src="docs/img/guia.png" alt="Guiado de cerca" width="100%"><br>Guiado, de cerca</td>
</tr>
</table>

<img src="docs/img/configurador.png" alt="Pestaña de configuración del configurador web" width="100%">

</details>

<sub>Pantallas del T-Echo sacadas en el PC con el mismo código de pantalla de la b164. Las posiciones, las estaciones y las medidas son de ejemplo. Mapa: © OpenStreetMap, OpenTopoMap (CC-BY-SA).</sub>

## 📡 Qué hace

| | |
| :--- | :--- |
| 🔁 **Repetidor** | Repite a los demás con tu indicativo en la ruta. Sin duplicados y con lista de indicativos que no quieres repetir. |
| 📍 **Rastreador** | Emite más si vas rápido y menos si vas despacio. Marca los giros. Perfiles de a pie, bici y coche. |
| ☀️ **Aguanta con el sol** | Con la batería baja avisa por radio y se duerme. Cuando el panel la recupera, despierta solo. [Cómo lo hace](#%EF%B8%8F-aguanta-solo-en-el-monte). |
| 🎛️ **Control remoto** | Pregúntale cómo está o cámbiale ajustes con un mensaje APRS. [Las órdenes](#%EF%B8%8F-control-remoto-por-radio). |
| 🧭 **Guiado** (T-Echo) | Te lleva por una ruta GPX o te devuelve por donde has venido. |
| 🌦️ **Tiempo y telemetría** | Con un sensor, sale en aprs.fi como estación meteorológica, con sus gráficas. |
| ✉️ **Mensajes** | Mensajes con acuse y reintentos, boletines y objetos en el mapa de los demás. |
| 💾 **Registro de viaje** | Guarda los recorridos en su memoria, sobrevive a los apagones y se descarga en GPX, KML o CSV. |
| 🔌 **Módem para otros programas** | TNC por USB en KISS o TNC2, para APRSdroid y compañía. |
| ⚙️ **Se configura sin instalar nada** | Desde Chrome o Edge, con ayuda en cada casilla. O desde el móvil, con la app. |

**Nunca se inventa una posición.** Si el rastreador no tiene GPS, no manda posición: avisa de que está buscando satélites. Con dos toques puedes mandar la última buena, con su hora real y el aviso `ULTIMA CONOCIDA`.

<details>
<summary><b>Los tres modos y cuándo manda posición</b></summary>

<br>

| Modo | Qué hace |
| :--- | :--- |
| **Repetidor** | Repite a los demás y anuncia su posición fija |
| **Rastreador** | Publica dónde estás, con rumbo, velocidad y altura |
| **Ambos** | Las dos cosas a la vez |

| Situación | ¿Manda posición? |
| :--- | :--- |
| Repetidor, al arrancar y cada X minutos | ✅ La fija, o la del GPS si lo tiene activado y con posición |
| Rastreador o Ambos, sin satélites | ❌ Solo el aviso de que los está buscando |
| Rastreador o Ambos, en movimiento | ✅ Según velocidad, giros y distancia |
| Rastreador o Ambos, parado | ✅ Cada 15 minutos |
| Dos toques al botón | ✅ La real, o la última conocida con su aviso |

[Todas las funciones, en una lista](docs/FUNCIONES.md).

</details>

## 🛡️ Aguanta solo en el monte

Un repetidor en una cumbre no puede fallar: si se queda colgado o pierde la configuración, toca subir a pie. Buena parte de esto viene de [NavaTastic](https://github.com/EA2OY/NavaTastic), nuestro firmware para repetidores solares de Meshtastic.

☀️ **Vuelve solo con el sol.** Con la batería agotada no se apaga de golpe: avisa por radio, lo desconecta todo y se duerme con unos **0,4 mA** (medido en la Faketec). Un circuito del propio chip vigila la tensión y lo despierta cuando el panel la ha recuperado de verdad.

| Batería | Qué hace el nodo | Qué se ve en el mapa |
| :--- | :--- | :--- |
| 🟢 **Bien** | Trabaja normal | Su baliza, con la tensión |
| 🟡 **Baja** | Sigue trabajando y avisa | `BAT BAJA` |
| 🟠 **Por debajo del corte** | Se asegura durante casi 3 minutos | `DORMIR` |
| 🔴 **Agotada** | Se despide y se duerme | `DURMIENDO HASTA EL SOL` |
| ☀️ **Recuperada** | Despierta y vuelve al trabajo | `NODO ONLINE` |

🔋 **No se duerme por una medida falsa.** La propia radio mete ruido en el medidor de batería. Por eso hacen falta **8 lecturas bajas seguidas, una cada 20 segundos**. Con una sola buena, vuelve a contar desde cero.

⏰ **Siempre tiene forma de despertar.** Si el circuito que vigila la tensión no se pudiera preparar, no se apaga del todo: duerme 15 minutos y lo vuelve a intentar.

💾 **Un corte de luz no le borra la configuración.** Guarda **dos copias**, cada una con su comprobación, y al grabar nunca toca la buena. Si una se estropea, usa la otra. Y con la batería por debajo de 3 V no escribe los ajustes, que es cuando la memoria se corrompe.

🧾 **El registro de viaje también sobrevive** a los cortes, y se recicla solo al llenarse.

🪪 **No pierde su nombre.** Al volver a los valores de fábrica conserva el indicativo, los operadores autorizados y el control remoto.

<details>
<summary><b>Las tensiones de cada placa</b></summary>

<br>

| Placa | Se duerme por debajo de | Despierta por encima de |
| :--- | :--- | :--- |
| Faketec + HT-RA62 | 3,40 V | 3,71 V |
| Faketec + E22P-433M30S | 3,50 V | 3,71 V |
| T-Echo y T-Echo Plus | 3,20 V | 3,40 V |

Son las de fábrica y se cambian en el configurador. En la Faketec sirven igual para litio y para 3 pilas NiMH. Enchufado al USB no se duerme nunca.

</details>

> [!NOTE]
> **En la próxima versión** (escrito, sin probar en las placas): un vigilante que reinicia el nodo si se queda colgado 2 minutos, otro que reinicia el GPS si deja de responder y, en la Faketec, la radio se recupera sola si falla.

## 🎛️ Control remoto por radio

Con un simple **mensaje APRS** manejas el nodo desde lejos, sin cable y sin subir al monte. Vale cualquier equipo o programa de APRS que mande mensajes y llegue al nodo por radio. **Viene apagado.**

**Para activarlo:** en el configurador, enciende el control por radio y escribe en la lista de operadores los indicativos que pueden mandar. Luego manda al nodo un mensaje con la orden, y te contesta con otro.

| Mensaje | Qué hace |
| :--- | :--- |
| `ping` | Comprobar que te oye |
| `status` · `bat` | Cómo está y cómo va de batería |
| `rxlog` | Qué ha oído últimamente |
| `beacon` | Mandar su baliza ahora |
| `mute` · `unmute` | Callarlo o devolverle la voz. Callado, sigue escuchando |
| `set <ajuste> <valor>` | Cambiar un ajuste. Por ejemplo, `set digiMode 1` |
| `reboot confirm` | Reiniciarlo |
| `factory_reset confirm` | Valores de fábrica, conservando indicativo y operadores |
| `help` | La lista de órdenes |

Los nombres de los ajustes están en el [protocolo](docs/protocol_config_v1.md).

> [!CAUTION]
> **La b164 solo mira el indicativo de quien manda**, y en APRS cualquiera puede escribir el de otro. Actívalo solo donde lo necesites. Y cuidado al cambiar la frecuencia o la potencia a distancia: puedes dejarlo sordo hasta que subas.

**Lo que viene en la próxima versión.** Está escrito y probado en el PC, pero **falta compilarlo y probarlo en las placas**:

| | |
| :--- | :--- |
| 🔐 **Órdenes con clave** | Lo que cambia algo irá firmado. Nadie podrá mandar con tu indicativo ni repetir una orden grabada |
| ⏪ **Cambios a prueba** | Frecuencia, potencia, modo o tensiones durarán 10 minutos. Si no los confirmas, se deshacen solos |
| 🪪 **Cambiar el indicativo a distancia** | También a prueba, y se confirma llamando al nuevo |
| 🌩️ **Dormirlo un rato** | `storm 60` lo dormirá una hora, por si viene tormenta |
| 📱 **Desde la app** | Con el móvil enchufado a otro nodo |

## 🔎 ¿Es para mi placa?

| Placa | ¿Sirve? | Cómo va |
| :--- | :--- | :--- |
| ✅ **Faketec V1 a V6 + HT-RA62** | Sí | Probada en el aire |
| ✅ **LilyGO T-Echo Plus** | Sí | Probada en el aire. Falta probar el guiado andando por la calle |
| ✅ **LilyGO T-Echo** | Sí | Probada en el aire. Falta probar el guiado andando por la calle |
| ⚠️ **Faketec / ProMicro + E22P-433M30S** (1 W) | Sí | Compila. Sin probar en la placa |
| ⛔ **Placas ESP32** (Heltec, TTGO, T-Beam) | No | Para esas mira el [firmware de CA2RXU](https://github.com/richonguzman/LoRa_APRS_iGate) |

Todas llevan el chip **nRF52840** y la radio **SX1262**. Las Faketec usan pantalla OLED y los T-Echo, tinta electrónica. Los sensores son opcionales y se detectan solos: BMP280, BME280, BME680, AHT20 e INA219.

## ⚡ Instalar

**1. Guarda lo que traía tu placa.** Toca dos veces el botón de reset: aparece una unidad de memoria. Copia su contenido al ordenador y así podrás volver atrás.

**2. Baja el fichero de tu placa** desde la [guía de grabación](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/flasher.html) o de aquí:

| Tu placa | Fichero |
| :--- | :--- |
| Faketec + **HT-RA62** | [Faketec_HT-RA62_433.uf2](firmware/release/KachoSystem_v1.0alpha_b164_Faketec_HT-RA62_433.uf2) |
| Faketec / ProMicro + **E22P-433M30S** | [Faketec_E22P-433M30S.uf2](firmware/release/KachoSystem_v1.0alpha_b164_Faketec_E22P-433M30S.uf2) |
| **LilyGO T-Echo** | [LilyGO_T-Echo_S140v7.uf2](firmware/release/KachoSystem_v1.0alpha_b164_LilyGO_T-Echo_S140v7.uf2) |
| **LilyGO T-Echo Plus** | [LilyGO_T-Echo-Plus_S140v7.uf2](firmware/release/KachoSystem_v1.0alpha_b164_LilyGO_T-Echo-Plus_S140v7.uf2) |

> [!CAUTION]
> **En los T-Echo, mira antes el fichero `INFO_UF2.TXT`** de esa unidad. Tiene que poner **`S140 version 7.x`**. Si pone 6, no lo grabes: pisarías parte del cargador y la placa podría quedar inservible.

**3. Cópialo a la unidad.** Cuando desaparece sola, está grabado. En el T-Echo usa un cable USB-A a USB-C: con C a C algunas unidades no se alimentan bien.

**4. Configúralo.** Abre el [configurador](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/) con Chrome o Edge en un ordenador, pulsa **Conectar** y pon tu **indicativo**, tus **coordenadas** y el **modo**. «Poner valores recomendados» rellena lo demás. El firmware no trae ningún indicativo puesto.

**5. Compruébalo.** Búscate en [aprs.fi](https://aprs.fi) o en la web de un iGate cercano. Lo que cuenta es la radio, no la pantalla.

<details>
<summary><b>Comprobar que el fichero ha llegado entero (SHA-256)</b></summary>

<br>

| Fichero | Fecha | Bytes | SHA-256 |
|---|---|---|---|
| `KachoSystem_v1.0alpha_b164_Faketec_E22P-433M30S.uf2` | 2026-09-22 | 744960 | `1D986E9A1A62313154F9C9C57C3B697FC451CBBF66128AC33C385D695A0EDBD4` |
| `KachoSystem_v1.0alpha_b164_Faketec_HT-RA62_433.uf2` | 2026-09-22 | 744960 | `DFBA1269F179D151361DB8A15C86332084A9FB4C00897259BBB40118869D0772` |
| `KachoSystem_v1.0alpha_b164_LilyGO_T-Echo-Plus_S140v7.uf2` | 2026-09-22 | 1096192 | `B68163875C0C8E245E1D82AB715765871A196A1E39710AF895A6C3484F97C188` |
| `KachoSystem_v1.0alpha_b164_LilyGO_T-Echo_S140v7.uf2` | 2026-09-22 | 1092096 | `8BAB4A9D0B1CEE1F9DB596A371C999828E11C012EE818959168B749643C58994` |

En PowerShell, dentro de la carpeta de descargas:

```powershell
Get-FileHash .\KachoSystem_*.uf2 -Algorithm SHA256
```

El nodo dice por USB qué versión lleva (`1.0alpha b164`), y coincide con el nombre del fichero.

</details>

<details>
<summary><b>Compilarlo tú</b></summary>

<br>

Con [PlatformIO](https://platformio.org/) y Python:

```bash
cd firmware
pio run -e faketec_sx1262_433      # Faketec + HT-RA62
pio run -e faketec_e22p_433        # Faketec + E22P-433M30S
pio run -e techo_s140v7            # LilyGO T-Echo
pio run -e techo_plus_s140v7       # LilyGO T-Echo Plus
```

El resultado queda en `.pio/build/<entorno>/firmware.uf2`.

</details>

## 🧭 Guiado y vuelta a casa (T-Echo)

El nodo no calcula caminos: **te sigue por una ruta que ya existe**. Puede ser la que acabas de andar o un GPX que le cargues.

| La ruta | Para qué | Cuánto cabe |
| :--- | :--- | :--- |
| 📍 **La que graba él solo** | Volver por donde has venido | Unos 68 km en total |
| 📥 **Cinco GPX tuyos** | Que te guíe por la ruta de otro | Unos 17 km cada uno |

En la pantalla tienes una flecha, el dibujo de la ruta, cuánto te desvías y cuánto te falta. Un toque corto cambia entre verla de cerca o entera.

> [!NOTE]
> **Parado no hay flecha: sale `ANDA UNOS PASOS`.** Sin brújula, el GPS no sabe hacia dónde miras hasta que te mueves.
> **Mientras te guía no graba**, y lo avisa con `NO GRABA`. Al acabar, entra en **Finalizar guiado**.

<details>
<summary><b>Los detalles y los límites</b></summary>

<br>

- **Graba un punto cada 10 metros** andando y uno por minuto si estás parado. No hay que darle a nada.
- **Volver a casa** enseña la lista de tus salidas, de la más nueva a la más vieja, con fecha, hora y metros. Eliges una y te lleva por ella al revés. «Casa» es donde empezaste.
- **Cuando se llena la memoria, borra lo más viejo.** Si se pierde el principio de una ruta, avisa con `Inicio perdido`.
- **Más de 5 horas sin apuntar nada** cuentan como otra salida.
- **Los GPX se cargan** desde la pestaña Guiado del configurador o desde la app. Si traen demasiados puntos, los simplifica.
- **Si te alejas más de 500 m**, la flecha apunta de vuelta a la ruta.
- **Las Faketec no lo llevan.**

</details>

**Apagar de verdad.** En los T-Echo, `Apagar` lo deja apagado del todo hasta que pulses reset. Viene bien para cargarlo en casa sin publicar dónde vives.

## 📱 La app Android

**APRS LoRa EA2OY** hace desde el móvil lo mismo que el configurador: ver el estado, cambiar ajustes, mandar una baliza, cargar una ruta y actualizar el firmware. Lleva el manual dentro, para leerlo sin cobertura.

[![Descargar la app](https://img.shields.io/badge/App%20Android%200.8.3-Descargar%20APK-32d77b?style=for-the-badge&logo=android&logoColor=white)](apk/APRS_LoRa_EA2OY_0.8.3-fase6.apk)

- **Se conecta con un cable USB-C a USB-C.** Este firmware no tiene Bluetooth.
- **Es una versión de pruebas**, fuera de la tienda y con firma de desarrollo. Android te avisará al instalarla.
- **No manda nada a ningún servidor.** Solo habla con el nodo que le enchufes.

<sub>SHA-256: `05372321197F61E2B2E0C8840A32098CDEC6D552DF2876544EC4346BFED76D7C` · 7,6 MB</sub>

## 📚 Manuales

| | |
| :--- | :--- |
| 📕 **Manual de usuario** | [PDF](assets/Manual_Kacho_System.pdf) o [en texto](MANUAL_USUARIO.md). Empieza por aquí: en lenguaje llano y con preguntas frecuentes |
| ⚡ **Grabar el firmware** | [Guía web, paso a paso](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/flasher.html) |
| 📋 **Funciones** | [La lista completa](docs/FUNCIONES.md) |
| 📶 **Uso del aire** | [Cuánto canal gasta y las normas de la red](docs/USO_DEL_AIRE.md) |
| 🔌 **Protocolo por USB** | [Para integrarlo en tu programa](docs/protocol_config_v1.md) |
| 🛠️ **El T-Echo por dentro** | [Hardware y fuentes](docs/HARDWARE_TECHO.md) |

## 🧪 Estado

**Versión 1.0 alpha, b164.** Estos fallos ya los conocemos:

- **«Ahorro de GPS» no ahorra.** En modo repetidor, el nodo apaga el GPS y lo vuelve a encender enseguida.
- **En el menú de la Faketec no se puede borrar una letra.** Escribe los textos desde el configurador.
- **«Fijar coords»** guarda la posición antes de los 20 segundos que debería esperar. Mejor úsalo cuando el GPS lleve un rato con buena señal.
- **Si el canal está ocupado** cuando toca la baliza del repetidor, se pierde hasta la siguiente.
- **El control remoto** solo mira el indicativo, y se puede imitar. [Más detalles](#%EF%B8%8F-control-remoto-por-radio).

**En camino.** Todo eso está ya corregido en el código de la próxima versión, junto con un menú del T-Echo más sencillo, mensajes que se contestan desde la pantalla y control remoto con clave. **Falta compilarlo y probarlo en las placas**, así que todavía no está publicado.

¿Has encontrado otro? [Cuéntamelo](https://github.com/EA2OY/EA2OY-APRS-SYSTEM/issues), con tu placa y la versión.

## 📊 Ficha técnica

| | |
| :--- | :--- |
| **Red** | 433,775 MHz · LoRa SF12 · 125 kHz · CR 4/5 |
| **Potencia** | Hasta 22 dBm con HT-RA62 · hasta 1 W con E22P |
| **Chip** | nRF52840, 1 MB de flash y 256 KB de RAM |
| **Alimentación** | Una celda de litio, 3 pilas NiMH o USB |
| **Dormido** | Unos 0,4 mA en la Faketec |
| **Pantalla** | OLED de 128×64 · tinta electrónica de 200×200 en los T-Echo |

## 🧩 Otros proyectos de la casa

- ⚙️ **[Configurador web](https://github.com/EA2OY/CONFIGURADOR-WEB-APRS-EA2OY)**: el de este nodo, con la guía de grabación.
- 🏔️ **[NavaTastic](https://github.com/EA2OY/NavaTastic)** y 📱 **[MeshNavarra Utility](https://github.com/EA2OY/MeshNavarra-Utility)**: firmware y app para la red **Meshtastic**. Es otra red, no sirven para este nodo.
- 🔥 **[FÉNIX](https://github.com/EA2OY/mchf-firmware-ea2oy)** (mcHF), 🐾 **[LINCE](https://github.com/EA2OY/LINCE-7300)** (IC-7300) y 📈 **[DipStick Lite ES](https://github.com/EA2OY/NanoVNA-DipStick)** (NanoVNA-H).

## ☕ Apoyo voluntario

Kacho System es **libre y gratuito**, hecho en ratos libres por y para radioaficionados. Si te sirve, puedes invitarme a un café y ayudar a pagar placas de pruebas:

<div align="center">

[![Apoyar en Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/ea2oy)

**¿Sin café? Una ⭐ en el repositorio también ayuda.**

</div>

## 🙏 Créditos y licencia

- **[Ricardo Guzmán, CA2RXU](https://github.com/richonguzman)**: su LoRa APRS es la referencia para que todos estos nodos se entiendan.
- **[Thomas Kolb, cfr34k](https://github.com/cfr34k/t-echo-lora-aprs)**: su firmware fue la guía para el T-Echo, y de ahí viene la letra DIN 1451 estrecha (MIT).
- **La malla de Navarra** y la gente del APRS español, por las pruebas y los avisos.

Licencia **[GPL v3](LICENSE)**, **sin garantía de ningún tipo**. [Avisos de terceros](firmware/THIRD_PARTY.md). Usa siempre **tu** indicativo: de lo que emite tu nodo respondes tú. 73 de **EA2OY**.

---

## 🌍 English

**Kacho System is APRS-over-LoRa firmware for 433 MHz: a digipeater and GPS tracker for nRF52840 boards with an SX1262 radio.** It repeats what it hears, reports where you are and looks after itself on a hilltop. It is **not an iGate**: these boards have no Wi-Fi, so an iGate has to hear it for you to show up on [aprs.fi](https://aprs.fi).

> [!WARNING]
> **Alpha version.** You need an amateur radio licence, and never transmit without an antenna. The device screens and the manuals are in Spanish; the web configurator is also in English.

| Board | Status |
| :--- | :--- |
| ✅ **Faketec V1 to V6 + HT-RA62** | Tested on the air |
| ✅ **LilyGO T-Echo Plus** | Tested on the air. Route guidance still needs an outdoor test |
| ✅ **LilyGO T-Echo** | Tested on the air. Route guidance still needs an outdoor test |
| ⚠️ **Faketec / ProMicro + E22P-433M30S** (1 W) | Builds, untested on hardware |
| ⛔ **ESP32 boards** | Not supported. See [CA2RXU's firmware](https://github.com/richonguzman/LoRa_APRS_iGate) |

**What it does**

- 🔁 **Digipeater, tracker or both**, with SmartBeaconing and walking, cycling and driving profiles.
- ☀️ **Solar friendly:** it warns over the air, sleeps on low battery and wakes up when the panel recovers it.
- 📍 **Never makes up a position.** With no GPS fix, the tracker sends none.
- 🧭 **Route guidance (T-Echo):** follow a GPX or walk back the way you came.
- 🌦️ **Weather and telemetry** charted on aprs.fi, with an optional sensor.
- ✉️ **Messages** with acks, bulletins and objects.
- 💾 **Trip log** exported as GPX, KML or CSV.
- 🔌 **USB TNC**, KISS or TNC2.

**Built to be left alone**

- ☀️ **Solar recovery.** On low battery it says goodbye over the air (`DURMIENDO HASTA EL SOL`, "sleeping until the sun"), drops to about 0.4 mA (measured on the Faketec) and wakes up by itself when the voltage recovers (`NODO ONLINE`).
- 🔋 **No false shutdowns.** It takes 8 low readings in a row, 20 seconds apart. One good reading starts the count again.
- ⏰ **It can always wake up.** If the voltage comparator cannot be armed, it sleeps for 15 minutes and tries again instead of switching off.
- 💾 **Two copies of the settings**, each with its own checksum. A power cut while saving leaves the previous one intact, and settings are never written below 3 V.
- 🪪 **A factory reset keeps** the callsign, the operator list and remote control.

| Board | Sleeps below | Wakes above |
| :--- | :--- | :--- |
| Faketec + HT-RA62 | 3.40 V | 3.71 V |
| Faketec + E22P-433M30S | 3.50 V | 3.71 V |
| T-Echo and T-Echo Plus | 3.20 V | 3.40 V |

**Remote control over the air**

Send the node a plain **APRS message** and it answers with another one. It is off by default: turn it on in the configurator and list the callsigns allowed to use it.

| Message | What it does |
| :--- | :--- |
| `ping` · `status` · `bat` · `rxlog` | Is it there, how is it, battery, last stations heard |
| `beacon` | Send its beacon now |
| `mute` · `unmute` | Stop or resume transmitting. It keeps listening |
| `set <key> <value>` | Change a setting, for example `set digiMode 1` ([keys](docs/protocol_config_v1.md)) |
| `reboot confirm` | Restart it |
| `factory_reset confirm` | Factory values, keeping callsign and operators |

> [!CAUTION]
> **b164 only checks the sender's callsign, which anyone can fake.** Enable it only where you need it, and be careful when changing frequency or power remotely.

**Coming next** (written and tested on a PC, not yet built or tested on hardware): signed commands with a key, risky changes that undo themselves after 10 minutes unless you confirm them, remote callsign change, timed sleep for storms, and a watchdog that restarts a hung node.

**Install**

1. Double-tap reset. A USB drive appears. Copy its contents to your computer as a backup.
2. Download the file for your board from the [flashing page](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/flasher.html) or [`firmware/release`](firmware/release). The SHA-256 table is [above](#-instalar).
3. **T-Echo only:** `INFO_UF2.TXT` must say **`S140 version 7.x`**. If it says 6, do not flash: you would overwrite part of the bootloader.
4. Copy the `.uf2` to the drive. It restarts by itself.
5. Open the [web configurator](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/) in desktop Chrome or Edge, press **EN** for English, connect, and set your callsign, coordinates and mode.

There is also an [Android app](apk/APRS_LoRa_EA2OY_0.8.3-fase6.apk) (test build) that works over a USB-C to USB-C cable. This firmware has no Bluetooth.

<details>
<summary><b>Words you will see on the T-Echo screen</b></summary>

<br>

| On screen | Meaning |
| :--- | :--- |
| `ANDA UNOS PASOS` | Take a few steps. With no compass, the GPS needs you to move to know your heading |
| `NO GRABA` | Your track is not being recorded while it guides you |
| `Finalizar guiado` | End guidance and start recording again |
| `Volver a casa` | Go back along one of your recorded tracks |
| `Inicio perdido` | The oldest part of the track has been overwritten |
| `Dormir` / `Apagar` | Sleep / power off until you press reset |

</details>

**Known issues in b164:** GPS power saving on digipeaters does not save anything, the Faketec menu cannot delete a letter, and radio remote control only checks the callsign, which can be spoofed, so leave it off. Fixes are written but not yet built or tested on hardware, so they are not published.

**Licence:** [GPL v3](LICENSE), no warranty. Thanks to Ricardo Guzmán CA2RXU and Thomas Kolb cfr34k.

<div align="center">

**73 de EA2OY**

</div>
