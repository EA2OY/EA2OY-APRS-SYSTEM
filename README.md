<div align="center">

<img src="docs/img/banner.gif" alt="Kacho System: tu sitio en el mapa, sin cobertura. Pantallas del nodo: estado, guiado por tracks, estaciones oídas, tiempo y posición" width="100%">

# Kacho System · firmware APRS por LoRa en 433 MHz

**Repetidor, rastreador e iGate APRS para Faketec, LilyGO T-Echo y placas ESP32. Sin cuotas y sin cobertura de móvil.**

Repite lo que oye, publica dónde estás y aguanta solo en el monte.

[![Descargar el firmware](https://img.shields.io/badge/Firmware-Descargar-32d77b?style=for-the-badge&logo=github&logoColor=white)](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/flasher.html)
[![Configurador web](https://img.shields.io/badge/Configurador-Abrir-1fa0b8?style=for-the-badge&logo=googlechrome&logoColor=white)](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/)
[![App Android](https://img.shields.io/badge/App%20Android-Descargar-3ddc84?style=for-the-badge&logo=android&logoColor=white)](#-la-app-android)
[![Manual de usuario](https://img.shields.io/badge/Manual-PDF-f0a63a?style=for-the-badge&logo=readthedocs&logoColor=white)](assets/Manual_Kacho_System.pdf)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-Invítame%20a%20un%20café-ff5e5b?style=for-the-badge&logo=kofi&logoColor=white)](https://ko-fi.com/ea2oy)

[![Estado: alpha](https://img.shields.io/badge/estado-alpha-c0392b)](#-estado)
[![Placas: nRF52840 y ESP32](https://img.shields.io/badge/placas-nRF52840%20·%20ESP32-555)](#-es-para-mi-placa)
[![Red: LoRa APRS 433,775 MHz](https://img.shields.io/badge/red-LoRa%20APRS%20433%2C775%20MHz-2ea44f)](#-ficha-técnica)
[![App: Android 8 o posterior](https://img.shields.io/badge/app-Android%208%20o%20posterior-3ddc84)](#-la-app-android)
[![Estrellas](https://img.shields.io/github/stars/EA2OY/EA2OY-APRS-SYSTEM?label=estrellas&color=ffd35c)](https://github.com/EA2OY/EA2OY-APRS-SYSTEM)
[![Licencia GPL v3](https://img.shields.io/badge/licencia-GPL%20v3-blue)](LICENSE)

[Pantallas](#-así-se-ve) · [Qué hace](#-qué-hace) · [iGate y WiFi](#-igate-y-configuración-por-wifi-esp32) · [Resiliencia](#%EF%B8%8F-aguanta-solo-en-el-monte) · [Control remoto](#%EF%B8%8F-control-remoto-por-radio) · [¿Es para mi placa?](#-es-para-mi-placa) · [Instalar](#-instalar) · [Guiado](#-guiado-y-vuelta-a-casa-t-echo) · [App Android](#-la-app-android) · [Manuales](#-manuales) · [Apoyar](#-apoyo-voluntario) · [English](#-english)

</div>

> [!WARNING]
> **Es una versión alpha, y hay dos para elegir:**
> - **b164, la recomendada.** Probada en el aire con la Faketec + HT-RA62, el T-Echo y el T-Echo Plus.
> - **b167, la nueva.** Trae todo lo que se cuenta aquí, pero **solo se ha probado en el ordenador, en ningún aparato**. Es la única para las placas ESP32. Pruébala en la mesa, no en un sitio al que cueste subir.
>
> Hace falta **licencia de radioaficionado**, y **no transmitas nunca sin antena**.

Con APRS mandas tu posición, el tiempo que hace o un mensaje por radio, y sale en mapas como [aprs.fi](https://aprs.fi). **Kacho System** convierte una placa pequeña y barata en un nodo de esa red. Déjalo en un tejado con un panel solar y repetirá a los demás. Mételo en la mochila y dirá por dónde vas.

**¿Es un iGate?** Con una placa **ESP32**, sí: sube a Internet lo que oye. La Faketec y los T-Echo no tienen WiFi, así que para salir en los mapas tiene que oírlos algún iGate, directamente o a través de un repetidor.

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
| 🌐 **iGate** (ESP32) | Une la radio con Internet por tu WiFi. [Cómo va](#-igate-y-configuración-por-wifi-esp32). |
| 🧭 **Guiado** (T-Echo) | Te lleva por una ruta GPX o te devuelve por donde has venido. |
| 🌦️ **Tiempo y telemetría** | Con un sensor, sale en aprs.fi como estación meteorológica, con sus gráficas. |
| ✉️ **Mensajes** | Mensajes con acuse y reintentos, boletines y objetos en el mapa de los demás. |
| 💾 **Registro de viaje** | Guarda los recorridos en su memoria, sobrevive a los apagones y se descarga en GPX, KML o CSV. |
| 🔌 **Módem para otros programas** | TNC por USB en KISS o TNC2, para APRSdroid y compañía. |
| ⚙️ **Se configura sin instalar nada** | Desde Chrome o Edge, con ayuda en cada casilla. Desde el móvil, con la app. Y en las ESP32, por WiFi y sin cable. |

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

## 🌐 iGate y configuración por WiFi (ESP32)

> [!NOTE]
> Nuevo en la **b167**, para LoRa32 V2.1, Heltec V3 y T-Beam. Probado en el ordenador con una red simulada; **falta probarlo en una placa**.

**Se configura desde el móvil, sin cable y sin instalar nada:**

1. El nodo nuevo crea su propia red, **Kacho-XXXX**, y la pantalla enseña el nombre y la clave.
2. Conéctate con el móvil. Si la página no sale sola, abre `http://4.3.2.1`.
3. Pon tu indicativo, tu posición y tu WiFi. Es el configurador de siempre, con todos los ajustes de tu placa.

Después puedes abrirlo desde la WiFi de casa, con la clave del nodo. Si esa WiFi falla, el nodo vuelve a crear la suya. Y cuando nadie la usa, la apaga para no gastar.

**Como iGate:**

| | |
| :--- | :--- |
| ⬆️ **Sube** | Lo que oye por radio y lo que emite él |
| ⬇️ **Baja** | Los mensajes para estaciones que ha oído hace poco, con límite para no llenar el canal |
| 🔁 **Si se cae Internet** | A los dos minutos empieza a repetir `WIDE1-1`, por si otro iGate los oye |
| 🔑 **Tus claves** | La de la WiFi y el passcode no se vuelven a enseñar ni se cambian por radio |

[Los detalles, en el manual](MANUAL_USUARIO.md).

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
| Placas ESP32 (b167) | 3,30 V | 3,60 V |

Son las de fábrica y se cambian en el configurador. En la Faketec sirven igual para litio y para 3 pilas NiMH. Enchufado al USB no se duerme nunca.

</details>

> [!NOTE]
> **Nuevo en la b167** (sin probar en las placas): un vigilante que reinicia el nodo si se queda colgado 2 minutos, otro que reinicia el GPS si deja de responder y, en la Faketec, la radio se recupera sola si falla.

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

**Con la b167 cambia para mejor.** Está probado en el ordenador, pero **falta probarlo en las placas**:

| | |
| :--- | :--- |
| 🔐 **Órdenes con clave** | Lo que cambia algo va firmado. Nadie puede mandar con tu indicativo ni repetir una orden grabada |
| ⏪ **Cambios a prueba** | Frecuencia, potencia, modo o tensiones duran 10 minutos. Si no los confirmas, se deshacen solos |
| 🪪 **Cambiar el indicativo a distancia** | También a prueba, y se confirma llamando al nuevo |
| 🌩️ **Dormirlo un rato** | `storm 60` lo duerme una hora, por si viene tormenta |
| 🔌 **Lo más delicado, solo por cable** | Borrarlo entero o devolverlo a los valores de fábrica ya no se puede por radio |

## 🔎 ¿Es para mi placa?

| Placa | ¿Sirve? | Cómo va |
| :--- | :--- | :--- |
| ✅ **Faketec V1 a V6 + HT-RA62** | Sí | Probada en el aire |
| ✅ **LilyGO T-Echo Plus** | Sí | Probada en el aire. Falta probar el guiado andando por la calle |
| ✅ **LilyGO T-Echo** | Sí | Probada en el aire. Falta probar el guiado andando por la calle |
| ⚠️ **Faketec / ProMicro + E22P-433M30S** (1 W) | Sí | Compila. Sin probar en la placa |
| 🧪 **LilyGO LoRa32 V2.1** (T3), 433 MHz | Sí, con iGate | Solo b167. Sin probar en la placa |
| 🧪 **Heltec WiFi LoRa 32 V3 y V3.2**, 433 MHz | Sí, con iGate | Solo b167. Sin probar en la placa |
| 🧪 **LilyGO T-Beam V1.0 a V1.2**, 433 MHz con SX1278 | Sí, con iGate | Solo b167. Sin probar en la placa |
| ⛔ **Las de 868/915 MHz, el T-Beam con SX1262 y el Supreme** | No | Para esas mira el [firmware de CA2RXU](https://github.com/richonguzman/LoRa_APRS_iGate) |

**¿Tienes una ESP32 de estas?** Me falta quien la pruebe: [cuéntame cómo te ha ido](https://github.com/EA2OY/EA2OY-APRS-SYSTEM/issues).

Los T-Echo llevan tinta electrónica y las demás, pantalla OLED. Los sensores son opcionales y se detectan solos: BMP280, BME280, BME680, AHT20 e INA219.

## ⚡ Instalar

### Faketec y T-Echo

**1. Guarda lo que traía tu placa.** Toca dos veces el botón de reset: aparece una unidad de memoria. Copia su contenido al ordenador y así podrás volver atrás.

**2. Baja el fichero de tu placa** desde la [guía de grabación](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/flasher.html) o de aquí:

| Tu placa | Recomendada | Nueva, sin probar |
| :--- | :--- | :--- |
| Faketec + **HT-RA62** | [b164](firmware/release/KachoSystem_v1.0alpha_b164_Faketec_HT-RA62_433.uf2) | [b167](firmware/release/KachoSystem_v1.0alpha_b167_Faketec_HT-RA62_433.uf2) |
| Faketec / ProMicro + **E22P-433M30S** | [b164](firmware/release/KachoSystem_v1.0alpha_b164_Faketec_E22P-433M30S.uf2) | [b167](firmware/release/KachoSystem_v1.0alpha_b167_Faketec_E22P-433M30S.uf2) |
| **LilyGO T-Echo** | [b164](firmware/release/KachoSystem_v1.0alpha_b164_LilyGO_T-Echo_S140v7.uf2) | [b167](firmware/release/KachoSystem_v1.0alpha_b167_LilyGO_T-Echo_S140v7.uf2) |
| **LilyGO T-Echo Plus** | [b164](firmware/release/KachoSystem_v1.0alpha_b164_LilyGO_T-Echo-Plus_S140v7.uf2) | [b167](firmware/release/KachoSystem_v1.0alpha_b167_LilyGO_T-Echo-Plus_S140v7.uf2) |

Si ya tienes el nodo configurado y vas a probar la b167, guarda antes una copia con **Exportar JSON**.

> [!CAUTION]
> **En los T-Echo, mira antes el fichero `INFO_UF2.TXT`** de esa unidad. Tiene que poner **`S140 version 7.x`**. Si pone 6, no lo grabes: pisarías parte del cargador y la placa podría quedar inservible.

**3. Cópialo a la unidad.** Cuando desaparece sola, está grabado. En el T-Echo usa un cable USB-A a USB-C: con C a C algunas unidades no se alimentan bien.

**4. Configúralo.** Abre el [configurador](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/) con Chrome o Edge en un ordenador, pulsa **Conectar** y pon tu **indicativo**, tus **coordenadas** y el **modo**. «Poner valores recomendados» rellena lo demás. El firmware no trae ningún indicativo puesto.

**5. Compruébalo.** Búscate en [aprs.fi](https://aprs.fi) o en la web de un iGate cercano. Lo que cuenta es la radio, no la pantalla.

### Placas ESP32

| Tu placa | Fichero |
| :--- | :--- |
| **LilyGO LoRa32 V2.1** | [LilyGO_LoRa32_V2.1_433.bin](firmware/release/KachoSystem_v1.0alpha_b167_LilyGO_LoRa32_V2.1_433.bin) |
| **Heltec V3 y V3.2** | [Heltec_V3_y_V3.2_433.bin](firmware/release/KachoSystem_v1.0alpha_b167_Heltec_V3_y_V3.2_433.bin) |
| **LilyGO T-Beam V1.0 a V1.2** (SX1278) | [LilyGO_T-Beam_V1.0-V1.2_SX1278_433.bin](firmware/release/KachoSystem_v1.0alpha_b167_LilyGO_T-Beam_V1.0-V1.2_SX1278_433.bin) |

1. **Pon la antena** y abre el [grabador de Espressif](https://espressif.github.io/esptool-js/) con Chrome o Edge.
2. Enchufa la placa y pulsa **Connect**. Si la Heltec no conecta, mantén PRG, pulsa RST y suelta.
3. Si llevaba **otro** firmware, pulsa antes **Erase Flash**. Borra todo lo que tuviera.
4. Escribe la dirección **`0x0`**, elige el fichero y pulsa **Program**.
5. Pulsa reset y [configúralo por WiFi](#-igate-y-configuración-por-wifi-esp32).

<details>
<summary><b>Comprobar que el fichero ha llegado entero (SHA-256)</b></summary>

<br>

| Fichero | Bytes | SHA-256 |
|---|---|---|
| `KachoSystem_v1.0alpha_b164_Faketec_E22P-433M30S.uf2` | 744960 | `1D986E9A1A62313154F9C9C57C3B697FC451CBBF66128AC33C385D695A0EDBD4` |
| `KachoSystem_v1.0alpha_b164_Faketec_HT-RA62_433.uf2` | 744960 | `DFBA1269F179D151361DB8A15C86332084A9FB4C00897259BBB40118869D0772` |
| `KachoSystem_v1.0alpha_b164_LilyGO_T-Echo-Plus_S140v7.uf2` | 1096192 | `B68163875C0C8E245E1D82AB715765871A196A1E39710AF895A6C3484F97C188` |
| `KachoSystem_v1.0alpha_b164_LilyGO_T-Echo_S140v7.uf2` | 1092096 | `8BAB4A9D0B1CEE1F9DB596A371C999828E11C012EE818959168B749643C58994` |
| `KachoSystem_v1.0alpha_b167_Faketec_E22P-433M30S.uf2` | 858624 | `C1A445511758CF4B71E72024CA175E2DFCE10557E2E7FE40B6361BDF6DF12F13` |
| `KachoSystem_v1.0alpha_b167_Faketec_HT-RA62_433.uf2` | 858624 | `3F377D68FD4AB922D3522E1B7B9D3D032DA5B59C77D55A792998D029AA5E642A` |
| `KachoSystem_v1.0alpha_b167_Heltec_V3_y_V3.2_433.bin` | 1411552 | `BACF619A63E4BE2719EF3402B184A7868886A72850D4997DECFAE129BEAF5F99` |
| `KachoSystem_v1.0alpha_b167_LilyGO_LoRa32_V2.1_433.bin` | 1461488 | `2DC819AB5DDEDB55188337A28BC24F326078371AEECDE94EF5086A7ED141EAED` |
| `KachoSystem_v1.0alpha_b167_LilyGO_T-Beam_V1.0-V1.2_SX1278_433.bin` | 1503936 | `75DB69D0D74BB7CD46A9CE1B3C38C4F4C5284AC9E2DB37A750FD5BAD788E5722` |
| `KachoSystem_v1.0alpha_b167_LilyGO_T-Echo-Plus_S140v7.uf2` | 909824 | `DC8F4FD13C4DA13A7838ABDEB0B2EA3CD00E0A977623E43E03F57314BB8E9DE8` |
| `KachoSystem_v1.0alpha_b167_LilyGO_T-Echo_S140v7.uf2` | 906240 | `DB31BA7CD12619D83623DBD9FB4FE072870C090753265DA7074EDAEC5FCEAF7F` |

En PowerShell, dentro de la carpeta de descargas:

```powershell
Get-FileHash .\KachoSystem_* -Algorithm SHA256
```

El nodo dice por USB qué versión lleva (por ejemplo, `1.0alpha b167`), y coincide con el nombre del fichero.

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
pio run -e lora32_v21              # LilyGO LoRa32 V2.1
pio run -e heltec_v3               # Heltec V3 y V3.2
pio run -e tbeam                   # LilyGO T-Beam con SX1278
```

El resultado queda en `.pio/build/<entorno>/`: `firmware.uf2`, o `firmware_completo.bin` en las ESP32. El código de esta carpeta es el de la b167; el de la b164 está en la [etiqueta b164](https://github.com/EA2OY/EA2OY-APRS-SYSTEM/tree/b164).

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

**Maneja el nodo desde el móvil, por cable y sin cobertura.** Hace falta porque los navegadores del móvil no dejan usar el configurador web por USB.

<div align="center">

[![Descargar la app](https://img.shields.io/badge/App%20Android%200.9.0-Descargar%20APK-3ddc84?style=for-the-badge&logo=android&logoColor=white)](https://github.com/EA2OY/EA2OY-APRS-SYSTEM/raw/main/apk/APRS_LoRa_EA2OY_0.9.0-fase7.apk)
[![Dudas y fallos](https://img.shields.io/badge/Dudas%20y%20fallos-Cuéntamelos-555?style=for-the-badge&logo=github&logoColor=white)](https://github.com/EA2OY/EA2OY-APRS-SYSTEM/issues)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-Invítame%20a%20un%20café-ff5e5b?style=for-the-badge&logo=kofi&logoColor=white)](https://ko-fi.com/ea2oy)

</div>

> [!WARNING]
> **La 0.9.0 es nueva y nadie la ha probado todavía en un teléfono.** Solo ha pasado pruebas en el ordenador.
> **Si tienes la 0.8.3, actualiza igualmente**: en ella no llegaban las respuestas del nodo a Ajustes ni a Acciones.

<table>
<tr>
<td width="50%" valign="top"><img src="docs/img/app_nodo.png" alt="Pestaña Nodo: batería, señal, tramas, GPS y botones para lo más usado" width="100%"><br><b>Nodo</b><br>Batería, señal, tráfico y GPS de un vistazo. Si algo conviene revisarlo, lo avisa.</td>
<td width="50%" valign="top"><img src="docs/img/app_oidas.png" alt="Pestaña Oídas: cinco estaciones con su distancia, rumbo y señal" width="100%"><br><b>Oídas</b><br>A quién oye tu nodo, a qué distancia, con qué rumbo y si llega directo o por un repetidor.</td>
</tr>
</table>

<details>
<summary><b>Más capturas: ajustes, acciones y tema oscuro</b></summary>

<br>

<table>
<tr>
<td width="33%" valign="top"><img src="docs/img/app_ajustes.png" alt="Pestaña Ajustes, con buscador" width="100%"><br><b>Ajustes</b><br>Todos, por secciones y con buscador.</td>
<td width="33%" valign="top"><img src="docs/img/app_acciones.png" alt="Pestaña Acciones" width="100%"><br><b>Acciones</b><br>Balizas, mensajes, boletines y diagnóstico.</td>
<td width="33%" valign="top"><img src="docs/img/app_oscuro.png" alt="Pestaña Nodo con el tema oscuro" width="100%"><br><b>Tema oscuro</b><br>Sigue al del teléfono.</td>
</tr>
</table>

</details>

<sub>Capturas sacadas en el ordenador con un nodo simulado. Indicativos y posiciones, inventados.</sub>

También guarda y recupera la configuración, carga rutas GPX, descarga tu recorrido, actualiza el firmware y lleva el manual dentro.

**Instalarla**

1. **Baja el APK** con el botón verde, desde el propio móvil. Hace falta **Android 8 o posterior**.
2. **Ábrelo.** Android te pedirá permiso para instalar desde el navegador y puede avisar de que no conoce al autor: es una versión de pruebas y no está en la tienda. Si tenías otra versión, se instala encima.
3. **Enchufa el nodo al móvil** con un cable USB-C a USB-C que sea de datos.
4. **Acepta el permiso de USB** y pulsa **Conectar**.

**Si el móvil no ve el nodo**, prueba con un adaptador OTG y un cable USB-A a USB-C: con C a C algunos T-Echo no se alimentan bien.

> [!NOTE]
> - **No hay Bluetooth.** La app trae esa opción, pero este firmware no la usa.
> - **Lleva dentro la b164 y la b167** para los T-Echo y las Faketec. Las ESP32 se graban desde el ordenador, y todavía no se ha probado la app con ellas.
> - **No manda nada a ningún servidor**: ni siquiera pide permiso de Internet.

<sub>SHA-256: `1D619A26D01B9E27898A0140B50D7E9F630089856F04ABD1872EDAC97A342812` · 9,2 MB</sub>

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

**Fallos conocidos de la b164**, la recomendada:

- **Al repetir** puede estropear los acentos y las posiciones Mic-E de algunos equipos Kenwood y Yaesu.
- **En las Faketec sin sensor INA219**, la tensión de batería que se ve y se emite está mal. El apagado por batería baja sí mide bien.
- **«Ahorro de GPS» no ahorra.** En modo repetidor, el nodo apaga el GPS y lo vuelve a encender enseguida.
- **En el menú de la Faketec no se puede borrar una letra.** Escribe los textos desde el configurador.
- **«Fijar coords»** guarda la posición antes de los 20 segundos que debería esperar. Mejor úsalo cuando el GPS lleve un rato con buena señal.
- **Si el canal está ocupado** cuando toca la baliza del repetidor, se pierde hasta la siguiente.
- **El control remoto** solo mira el indicativo, y se puede imitar. [Más detalles](#%EF%B8%8F-control-remoto-por-radio).

**En la b167 todo eso está corregido.** También trae un menú del T-Echo más sencillo, mensajes que se contestan desde la pantalla, control remoto con clave, las tres placas ESP32, el iGate y la configuración por WiFi. Está probada a fondo en el ordenador, pero **falta probarla en las placas**.

¿Has encontrado otro? [Cuéntamelo](https://github.com/EA2OY/EA2OY-APRS-SYSTEM/issues), con tu placa y la versión.

## 📊 Ficha técnica

| | |
| :--- | :--- |
| **Red** | 433,775 MHz · LoRa SF12 · 125 kHz · CR 4/5 |
| **Potencia** | Hasta 22 dBm con HT-RA62 y Heltec V3 · 20 dBm con LoRa32 y T-Beam · hasta 1 W con E22P |
| **Chip** | nRF52840, o ESP32 / ESP32-S3 en las placas con WiFi |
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

**Kacho System is APRS-over-LoRa firmware for 433 MHz: a digipeater and GPS tracker for nRF52840 boards, and also an iGate on ESP32 boards.** It repeats what it hears, reports where you are and looks after itself on a hilltop. The nRF52840 boards have no Wi-Fi, so an iGate has to hear them for you to show up on [aprs.fi](https://aprs.fi).

> [!WARNING]
> **Alpha version, with two builds.** **b164 is the recommended one**, tested on the air. **b167 is new and has only been tested on a PC, never on a board**; it is the only one for ESP32. Try it on the bench first.
>
> You need an amateur radio licence, and never transmit without an antenna. The device screens and the manuals are in Spanish; the web configurator is also in English.

| Board | Status |
| :--- | :--- |
| ✅ **Faketec V1 to V6 + HT-RA62** | Tested on the air |
| ✅ **LilyGO T-Echo Plus** | Tested on the air. Route guidance still needs an outdoor test |
| ✅ **LilyGO T-Echo** | Tested on the air. Route guidance still needs an outdoor test |
| ⚠️ **Faketec / ProMicro + E22P-433M30S** (1 W) | Builds, untested on hardware |
| 🧪 **LilyGO LoRa32 V2.1**, 433 MHz | b167 only, untested on hardware |
| 🧪 **Heltec WiFi LoRa 32 V3 / V3.2**, 433 MHz | b167 only, untested on hardware |
| 🧪 **LilyGO T-Beam V1.0 to V1.2**, 433 MHz with SX1278 | b167 only, untested on hardware |
| ⛔ **868/915 MHz boards, T-Beam with SX1262, Supreme** | Not supported. See [CA2RXU's firmware](https://github.com/richonguzman/LoRa_APRS_iGate) |

**What it does**

- 🔁 **Digipeater, tracker or both**, with SmartBeaconing and walking, cycling and driving profiles.
- 🌐 **iGate (ESP32, b167):** sends what it hears to APRS-IS and brings messages down for stations it heard recently.
- 📶 **Wi-Fi setup (ESP32, b167):** a new node creates its own `Kacho-XXXX` network and shows the key on screen. Connect your phone and open `http://4.3.2.1`: no cable, no app.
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
| ESP32 boards (b167) | 3.30 V | 3.60 V |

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

**New in b167** (tested on a PC, not yet on hardware): signed commands with a key, risky changes that undo themselves after 10 minutes unless you confirm them, remote callsign change, timed sleep for storms, and a watchdog that restarts a hung node. A factory reset is no longer possible over the air.

**Install (Faketec and T-Echo)**

1. Double-tap reset. A USB drive appears. Copy its contents to your computer as a backup.
2. Download the file for your board from the [flashing page](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/flasher.html) or [`firmware/release`](firmware/release). The SHA-256 table is [above](#-instalar).
3. **T-Echo only:** `INFO_UF2.TXT` must say **`S140 version 7.x`**. If it says 6, do not flash: you would overwrite part of the bootloader.
4. Copy the `.uf2` to the drive. It restarts by itself.
5. Open the [web configurator](https://ea2oy.github.io/CONFIGURADOR-WEB-APRS-EA2OY/) in desktop Chrome or Edge, press **EN** for English, connect, and set your callsign, coordinates and mode.

**Install (ESP32)**

Open [Espressif's web flasher](https://espressif.github.io/esptool-js/) in Chrome or Edge, connect, press **Erase Flash** if the board had other firmware, set the address to **`0x0`**, pick your `.bin` from [`firmware/release`](firmware/release) and press **Program**. Fit the antenna first.

**Android app**

[![Download the app](https://img.shields.io/badge/Android%20app%200.9.0-Download%20APK-3ddc84?style=for-the-badge&logo=android&logoColor=white)](https://github.com/EA2OY/EA2OY-APRS-SYSTEM/raw/main/apk/APRS_LoRa_EA2OY_0.9.0-fase7.apk)

Status, settings, messages, GPX routes, firmware updates and the stations your node hears, with distance and bearing. In English and Spanish, over USB, with no Internet permission. [Screenshots](#-la-app-android).

1. Download the APK on your phone (**Android 8 or later**) and allow the browser to install it. It is a test build, not on the store, so Android may warn you.
2. Plug the node in with a USB-C to USB-C data cable, accept the USB permission and tap **Connect**. If the phone does not see it, try an OTG adapter and a USB-A to USB-C cable.

> [!WARNING]
> **0.9.0 is new and has not been tried on a real phone yet.** If you have 0.8.3, update anyway: Settings and Actions never got the node's replies. This firmware has no Bluetooth, even though the app shows the option.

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

**Known issues in b164:** digipeating can corrupt accented characters and some Mic-E positions, battery voltage is wrong on Faketec boards without an INA219, GPS power saving on digipeaters does not save anything, the Faketec menu cannot delete a letter, and radio remote control only checks the callsign, which can be spoofed, so leave it off. All of this is fixed in b167, which still needs testing on hardware.

**Licence:** [GPL v3](LICENSE), no warranty. Thanks to Ricardo Guzmán CA2RXU and Thomas Kolb cfr34k.

**Support:** it is free and made in spare time. If you find it useful, you can buy me a coffee, or leave a ⭐.

[![Support on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/ea2oy)

<div align="center">

**73 de EA2OY**

</div>
