#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# ThereWolf, tested, into dist/: the installer page, the firmware package and the phone's page. (measuring/ has its own files.)
#   FM1B_OPEN_TC  pi32v2-llvm's bin/ (default ~/.pi32v2-llvm/current/bin; tools/pi32v2.lock has the version)
#   AC79_SDK      the three SDK files every package carries (else fetched into base/.toolchain)
set -e
cd "$(dirname "$0")"
tools/get_base.sh
export FM1B_OPEN_TC="${FM1B_OPEN_TC:-$HOME/.pi32v2-llvm/current/bin}"
[ -x "$FM1B_OPEN_TC/clang" ] || { echo "build.sh: no pi32v2-llvm in $FM1B_OPEN_TC (tools/pi32v2.lock)"; exit 1; }
SDK=cpu/wl82/tools/uboot.boot
[ -f "${AC79_SDK:-/none}/$SDK" ] || [ -f "base/.toolchain/ac79-sdk/$SDK" ] || base/tools/setup_toolchain.sh --only ac79-sdk
rm -rf dist; mkdir -p dist build docs/img
python3 base/tools/build.py app --host > build/host.log 2>&1 || { tail -20 build/host.log; exit 1; }
cc -O2 -w -DAIR_POOL= -Iapp/dsp -Ibase/include tests/engine/clock_test.c app/dsp/air.c -lm -o build/clock_test && build/clock_test > build/clock.log || { cat build/clock.log; exit 1; }
cc -O2 -w -DAIR_POOL= -Iapp/dsp -Ibase/include tests/engine/air_test.c app/dsp/air.c -lm -o build/air_test && build/air_test > build/engine.log || { cat build/engine.log; exit 1; }
tail -1 build/engine.log
app/build/host/therewolf_host app/tests/basic.txt build > build/test.log || { grep -v "  ok" build/test.log; exit 1; }
app/build/host/therewolf_host app/tests/arp.txt build > build/arp.log || { grep -v "  ok" build/arp.log; exit 1; }
app/build/host/therewolf_host app/tests/keys_play.txt build > build/keys_play.log || { grep -v "  ok" build/keys_play.log; exit 1; }
app/build/host/therewolf_host app/tests/roll.txt build > build/roll.log || { grep -v "  ok" build/roll.log; exit 1; }
app/build/host/therewolf_host app/tests/hand.txt build > build/hand.log || { grep -v "  ok" build/hand.log; exit 1; }
app/build/host/therewolf_host app/tests/choir.txt build > build/choir.log || { grep -v "  ok" build/choir.log; exit 1; }
app/build/host/therewolf_host app/tests/fingers.txt build > build/fingers.log || { grep -v "  ok" build/fingers.log; exit 1; }
app/build/host/therewolf_host app/tests/drums.txt build > build/drums.log || { grep -v "  ok" build/drums.log; exit 1; }
app/build/host/therewolf_host app/tests/paint.txt build > build/paint.log || { grep -v "  ok" build/paint.log; exit 1; }
app/build/host/therewolf_host app/tests/scan.txt build > build/scan.log || { grep -v "  ok" build/scan.log; exit 1; }
app/build/host/therewolf_host app/tests/live.txt build > build/live.log || { grep -v "  ok" build/live.log; exit 1; }
app/build/host/therewolf_host app/tests/face_choir.txt build > build/face_choir.log || { grep -v "  ok" build/face_choir.log; exit 1; }
app/build/host/therewolf_host app/tests/two.txt build > build/two.log || { grep -v "  ok" build/two.log; exit 1; }
app/build/host/therewolf_host app/tests/shake.txt build > build/shake.log || { grep -v "  ok" build/shake.log; exit 1; }
app/build/host/therewolf_host app/tests/strum.txt build > build/strum.log || { grep -v "  ok" build/strum.log; exit 1; }
app/build/host/therewolf_host app/tests/track.txt build > build/track.log || { grep -v "  ok" build/track.log; exit 1; }
app/build/host/therewolf_host app/tests/genre.txt build > build/genre.log || { grep -v "  ok" build/genre.log; exit 1; }
app/build/host/therewolf_host app/tests/play.txt build > build/play.log || { grep -v "  ok" build/play.log; exit 1; }
app/build/host/therewolf_host app/tests/pages.txt build > build/pages.log || { grep -v "  ok" build/pages.log; exit 1; }
python3 tests/midi_out.py app/build/host/therewolf_host 40 > build/midi_out.log || { cat build/midi_out.log; exit 1; }
app/build/host/therewolf_host app/tests/midi_page.txt build > build/midi_page.log || { grep -v "  ok" build/midi_page.log; exit 1; }
tail -1 build/midi_out.log
python3 tests/midi_in.py app/build/host/therewolf_host
app/build/host/therewolf_host app/tests/midi_in.txt build > build/midi_in.log || { grep -v "  ok" build/midi_in.log; exit 1; }
for m in 0 1 2; do for b in 0 1 2; do echo $m $b; done; done | xargs -P 4 -L 1 sh -c 'TW_MODE=$0 TW_BY=$1 app/build/host/therewolf_host app/tests/audit.txt build > build/audit$0$1.log || true'       # (a way of playing, and of choosing notes, each)
for m in 00 01 02 10 11 12 20 21 22; do grep -q "ok audit == 0" build/audit$m.log || { grep -v "  ok" build/audit$m.log; exit 1; }; done
node tests/hand_roll.mjs
TW_KEYS=tests/data/keys_battery_made.txt app/build/host/therewolf_host app/tests/mini_battery.txt build > build/mini.log || { grep -v "  ok" build/mini.log; exit 1; }
cat tests/data/keys_battery_made.txt tests/data/keys_usb.txt tests/data/keys_battery_made.txt > build/keys_long.txt
TW_KEYS=build/keys_long.txt app/build/host/therewolf_host app/tests/mini_test.txt build > build/mini.log || { grep -v "  ok" build/mini.log; exit 1; }
TW_USB=1 TW_KEYS=tests/data/keys_usb.txt app/build/host/therewolf_host app/tests/mini.txt build > build/mini.log || { grep -v "  ok" build/mini.log; exit 1; }
TW_USB=1 TW_KEYS=tests/data/keys_usb.txt app/build/host/therewolf_host app/tests/mini_keys.txt build > build/mini.log || { grep -v "  ok" build/mini.log; exit 1; }
TW_USB=1 TW_KEYS=tests/data/keys_usb.txt app/build/host/therewolf_host app/tests/mini_drone.txt build > build/mini.log || { grep -v "  ok" build/mini.log; exit 1; }
TW_USB=1 TW_ROWS=tests/data/rows_slide.txt app/build/host/therewolf_host app/tests/mini_slide.txt build > build/mini.log || { grep -v "  ok" build/mini.log; exit 1; }
TW_USB=1 TW_ROWS=tests/data/rows_press.txt app/build/host/therewolf_host app/tests/mini_slide_keys.txt build > build/mini.log || { grep -v "  ok" build/mini.log; exit 1; }
app/build/host/therewolf_host app/tests/ease.txt build > build/ease.log || { grep -v "  ok" build/ease.log; exit 1; }
echo "ok simulator"
TW_USB=1 TW_KEYS=tests/data/keys_usb.txt app/build/host/therewolf_host app/tests/screens.txt build > /dev/null   # the guide's pictures
for s in start wand hand mini sound glide reach fade vibrato controls fx phone arp arphome arptime arpmix time turn large choir punch mouth fingers drums pattern turing shake midi paint wobble two character slide strum song chords; do cp build/screen-$s.png docs/img/; done
cp build/screen-contrast.png docs/img/
cp build/genre_full.png docs/img/screen-genre.png
node tests/wand_test.mjs
node tests/scan_test.mjs
# (the simulator's live mode comes with companion, which the FM-1's own build leaves out: a copy with it on)
mkdir -p build/serve && cp -r app/app.c app/app.h app/*.inc app/tests app/fm1.toml app/words.tsv app/dsp build/serve/ && sed -i 's/^ble = true.*/&\ncompanion = true/' build/serve/fm1.toml
python3 base/tools/build.py build/serve --host > build/serve.log 2>&1 || { tail -20 build/serve.log; exit 1; }
TW_KEYS=build/keys_long.txt node tests/mini_usb.mjs build/serve/build/host/therewolf_host
node tests/genre_usb.mjs build/serve/build/host/therewolf_host || exit 1
node tests/usb_check.mjs build/serve/build/host/therewolf_host
rm -f app/build/*.fwsc                      # (a build that fails must not leave the last one to be taken for it)
# X.Y.Z in app/app.h is a release, with an identity of its own; with -dev after it a development build
V=$(sed -n 's/^#define APP_VERSION "\(.*\)"/\1/p' app/app.h)
case "$V" in
*-*) python3 base/tools/build.py app > build/device.log 2>&1 || { tail -30 build/device.log; exit 1; } ;;
*) python3 base/tools/build.py app --release "$V" > build/device.log 2>&1 || { tail -30 build/device.log; exit 1; }
   mv "app/build/therewolf-$V.fwsc" app/build/therewolf.fwsc ;;
esac
grep "image " build/device.log
cp app/build/therewolf.fwsc dist/
python3 -c "import sys; print(open('web/wand.html').read().replace('/*FINGERS*/', open('web/fingers.js').read()).replace('/*PAINT*/', open('web/paint.js').read()).replace('/*STRUM*/', open('web/strum.js').read()), end='')" > dist/wand.html
python3 tools/make_installer.py app/build/therewolf.fwsc dist
if node -e "require('playwright')" 2>/dev/null || [ -n "$PLAYWRIGHT_FROM" ]; then node tests/installer.mjs; fi
# the emulator and the web site (build/pages), where there is Zig 0.17 (ZIG, or base/tools/setup_toolchain.sh)
if [ -n "$ZIG" ] || command -v zig > /dev/null || [ -x base/.toolchain/zig/zig ]; then
    python3 base/tools/build.py app --web > build/web.log 2>&1 || { tail -20 build/web.log; exit 1; }
    python3 tools/make_pages.py build/pages
    if [ -n "$PLAYWRIGHT_FROM" ]; then
        python3 -m http.server -d build/pages 8791 --bind 127.0.0.1 > /dev/null 2>&1 & served=$!
        sleep 2; node tests/controls.mjs http://localhost:8791/ build/serve/build/host/therewolf_host || { kill $served; exit 1; }
        kill $served
    fi
    # (then, in a browser: python3 -m http.server -d build/pages 8790 and node tests/site.mjs http://localhost:8790/)
fi
(cd dist && (sha256sum * 2>/dev/null || shasum -a 256 *) > ../build/SHA256SUMS && mv ../build/SHA256SUMS .)
