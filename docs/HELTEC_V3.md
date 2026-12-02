# Heltec V3: compilación y pruebas iniciales

## Estado

Integración de desarrollo `BlastMesh-0.1.0-dev`, no release estable.
Compilación ESP32-S3 y pruebas simuladas realizadas; falta banco físico, comprobación
con bridge-msc y recepción en el mapa. No confundir un subconjunto Companion con
un firmware Companion completo para teléfonos.

Hardware objetivo: Heltec WiFi LoRa 32 V3 con ESP32-S3, SX1262 y flash de 8 MB.
No confundir con Heltec V2, V4 o variantes con otro módulo RF.

## Mapeo del perfil upstream

| Señal SX1262 | GPIO |
|---|---|
| NSS | 8 |
| SCK | 9 |
| MOSI | 10 |
| MISO | 11 |
| BUSY | 13 |
| DIO1 | 14 |

DIO2 controla el conmutador RF; DIO3 alimenta el TCXO a 1.8 V.
Se conserva el manejo de reset del perfil upstream, que usa RADIOLIB_NC.
USB de esta placa pasa por CP210x/UART a 115200 y normalmente aparece como ttyUSB0.
No usa el controlador USB CDC nativo del ESP32-S3.
CPU: 160 MHz. Pantalla, SNMP, portal web, OTA web y Room Server no habilitados.

## Compilar en Linux

```bash
sudo apt update
sudo apt install -y git python3-venv g++ libssl-dev
git clone https://github.com/Monodevel/BlastMesh.git
cd BlastMesh
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
.venv/bin/python tools/prepare.py
bash tests/run.sh
PLATFORMIO_SETTING_ENABLE_TELEMETRY=no .venv/bin/pio run \
  -d .build/MeshCore -e blastmesh_heltec_v3 -t mergebin
```

prepare.py verifica por SHA256 el upstream fijado, coloca las fuentes completas
en .build/MeshCore e integra firmware/overlay. No modifica el equipo conectado.
Las dependencias de PlatformIO se descargarán en la primera compilación.
Los archivos salen en `.build/MeshCore/.pio/build/blastmesh_heltec_v3/`.
`firmware.bin` es una aplicación; `firmware-merged.bin` contiene también bootloader y particiones.
No son intercambiables al flashear. No usar la imagen merged para actualizar sin revisar particiones y respaldos.

No se incluye flasheo automático en esta etapa. Antes del banco físico, comprobar tabla
de particiones y respaldar configuración e identidad. Un filesystem corrupto no se autoformatea;
únicamente se inicializa si toda su partición está borrada (0xFF).

## Consola

En el servidor, bridge-msc debe ser el único propietario habitual del USB.
Deshabilitar el mux y el observer externo de las versiones anteriores.
La consola usa el mismo protocolo binario USB, no un terminal ASCII sobre ttyUSB0.

```bash
sudo bash tools/maintenance.sh --command base.status
sudo bash tools/maintenance.sh
```

El script toma `/run/blastmesh-restart.lock`, pausa el bridge y restaura sólo si estaba
activo. No elimina servicios ni cambia credenciales. Si otro cron ignora ese bloqueo,
retirar su reinicio periódico antes de usar mantenimiento.

Dentro de la consola, ejemplos (sustituir valores):

```text
ver
password CLAVE_PROPIA
set name RPT-CJC-CD1DED-BASE
set radio 927.875,62.5,8,5
set repeat on
set lat -22.455998
set lon -68.920894
set wifi.ssid TU_RED_2G4
set wifi.pwd TU_CLAVE
set mqtt.iata CJC
set mqtt1.preset custom
set mqtt1.server wss://mqtt-msc.meshchile.cl:443/mqtt
set mqtt1.audience mqtt-msc.meshchile.cl
set mqtt2.preset none
set mqtt.rx on
set mqtt.tx advert
set mqtt.packets on
set mqtt.status on
set mqtt.interval 5
set timezone America/Santiago
channel hashtag 1 bots
channel hashtag 2 emergencias
reboot
```

La clave de administrador nativa admite hasta 15 bytes. No dejar `password` como clave definitiva.
La consola no guarda historial; sí debe evitarse publicar capturas que contengan claves.
Public (slot 0) usa la clave pública estándar MeshCore; bots/emergencias se derivan de hashtags.
Que los nombres coincidan no garantiza compatibilidad si otra red usa claves diferentes.
`mqtt.rx` significa capturar RF recibida hacia el mapa. `mqtt.tx advert` significa publicar
los anuncios propios al mapa; **no** habilita bajada MQTT a RF. El observer upstream es publicador,
no puente de mensajes nacionales de canal.

Tras reboot, volver a abrir consola y comprobar:

```text
get radio
get repeat
get link.status
get mqtt.stats
base.status
advert
```

## bridge-msc

En su EnvironmentFile existente, mantener credenciales y seleccionar USB:

```ini
MC_TRANSPORT=serial
MC_ADDRESS=/dev/ttyUSB0
MC_BAUD=115200
CHANNELS=Public:0,emergencias:2
OBS_ENABLED=false
```

El usuario del servicio necesita acceso real al dispositivo (dialout y passthrough LXC).
`OBS_ENABLED=false` sólo desactiva la observabilidad del bridge Linux, no la del Heltec.
La compatibilidad de extremo a extremo con la versión instalada del bridge está pendiente de banco.
No activar bots en el puente inicialmente. La retransmisión LoRa normal de esos paquetes sigue independiente.

## Protección y límites

- Cada arranque comienza con USB → RF deshabilitado; RF → USB permanece disponible.
- `base.tx on` permite pruebas de bajada hasta reiniciar; `base.tx off` la vuelve a bloquear.
- Habilitar bajada únicamente después de asignar un único gateway a esa cobertura RF.
- Máximo de 3 s de crédito de aire estimado, reposición de 1 ms por cada 20 ms (5%) y separación mínima de 10 s.
- Este presupuesto limita sólo inyecciones USB, no el total de repetición, anuncios o administración RF.
- La reserva inicial permite hasta 3 s de ráfaga; no equivale a un 5% estricto en toda ventana corta.
- Ocho mensajes pendientes, caducidad 120 s; al llenarse se descarta el nuevo, con contador.
- Cuatro respuestas UART pendientes; trabajo de lectura/escritura limitado por vuelta.
- Caché de 32 huellas SHA-256 truncadas a 128 bits, durante 5 minutos: deduplica contenido exacto
  (canal, timestamp y texto), no transformaciones arbitrarias realizadas por gateways ajenos.
- El límite de diez segundos y el presupuesto pueden producir un error Companion al bridge;
  un reintento o rechazo debe inspeccionarse como parte del banco. No se encola tráfico nacional ilimitado.

Dos gateways pueden crear mensajes nuevos distintos a partir del mismo original: estos filtros locales
no resuelven por sí solos esa carrera. El filtrado semántico/coordinación en bridge-msc queda pendiente.
No anunciar que el problema global de bucles está resuelto con esta primera integración.
