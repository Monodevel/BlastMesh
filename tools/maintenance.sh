#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [ "$(id -u)" != 0 ]; then echo 'Ejecuta con sudo para pausar/restaurar bridge-msc.' >&2; exit 1; fi
exec 9>/run/blastmesh-restart.lock
flock -n 9 || { echo 'Hay otra operacion de mantenimiento.' >&2; exit 1; }
was_active=0
if systemctl is-active --quiet bridge-msc; then was_active=1; fi
restore() { if [ "$was_active" = 1 ]; then systemctl start bridge-msc; fi; }
trap restore EXIT
systemctl stop bridge-msc
# El mux antiguo debe estar deshabilitado; no lo reiniciar al salir.
if systemctl is-active --quiet blastmesh-usb-mux; then
 echo 'Deshabilita primero el mux antiguo; este firmware usa USB directo.' >&2; exit 1
fi
.venv/bin/python tools/console.py "$@"
