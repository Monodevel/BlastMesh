#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
flags=(-std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -Ifirmware/overlay/src)
c++ "${flags[@]}" tests/test_air.cpp -o "$work/air"
"$work/air"
c++ "${flags[@]}" -DBLASTMESH_HOST_TEST -Itests/stubs tests/test_usb.cpp firmware/overlay/src/blastmesh/BaseUSB.cpp -lcrypto -o "$work/usb"
"$work/usb"
python3 -m py_compile tools/prepare.py tools/console.py
bash -n tools/maintenance.sh
