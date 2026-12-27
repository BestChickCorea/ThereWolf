#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The wand page on an Android phone plugged into this computer, with nothing published: Chrome allows Bluetooth and motion only on
# https pages and on localhost, and adb makes this computer's port the phone's own localhost. The phone needs USB debugging on.
set -e
cd "$(dirname "$0")/../web"
command -v adb >/dev/null || { echo "serve_wand.sh: no adb (Android platform tools: brew install android-platform-tools)"; exit 1; }
adb reverse tcp:8616 tcp:8616
echo "On the phone, in Chrome: http://localhost:8616/wand.html   (Ctrl-C stops)"
echo "Once the page is open the cable can come out."
exec python3 -m http.server 8616 --bind 127.0.0.1
