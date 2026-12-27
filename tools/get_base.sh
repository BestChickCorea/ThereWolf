#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Fetches fm1-base into base/, at the commit ThereWolf was tested with, and adds ThereWolf's hooks:
#   the key row as an antenna (felucca-bsp), each Bluetooth packet's strength words, Wi-Fi beacons listened to,
#   a faster Bluetooth link asked for again (fm1-base).
# Each is compiled only for an app whose app.h asks (APP_FIELD, APP_BLE_SIGNAL, APP_WIFI_LISTEN, APP_BLE_FAST).
set -e
cd "$(dirname "$0")/.."
[ -d base ] || git clone https://github.com/charlesvestal/fm1-base base
if [ -z "$(git -C base status --porcelain)" ]; then
    git -C base checkout -q a40f9e8d9f907b8fb741e09f60bc1379c7a21ae1
    git -C base submodule update --init --recursive
fi
add() { git -C "$1" apply --reverse --check "$2" 2>/dev/null || git -C "$1" apply "$2"; }
add base "$PWD/tools/patches/fm1-base.patch"
add base/bsp "$PWD/tools/patches/felucca-bsp.patch"
