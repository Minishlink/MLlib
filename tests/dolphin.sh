#!/bin/bash
# Runs the tests of the Wii in Dolphin, with its own settings folder. They report through its log, then exit.
# Usage: tests/dolphin.sh <tests.dol> <output folder>. The files of tests/wii/data are on the SD card
set -eu

DOLPHIN=${DOLPHIN:-/Applications/Dolphin.app/Contents/MacOS/Dolphin}
[ -x "$DOLPHIN" ] || { echo "Dolphin not found at $DOLPHIN (set DOLPHIN=<path>)"; exit 1; }

DOL=$1
OUT=$2
rm -rf "$OUT"
mkdir -p "$OUT/Config" "$OUT/Load/WiiSDSync"
cp "$(dirname "$0")"/wii/data/* "$OUT/Load/WiiSDSync/"

cat > "$OUT/Config/Dolphin.ini" <<INI
[Analytics]
Enabled = False
PermissionAsked = True
[AutoUpdate]
UpdateTrack =
[Core]
WiiSDCard = True
WiiSDCardEnableFolderSync = True
WiiSDCardAllowWrites = True
[DSP]
Backend = No Audio Output
DumpAudio = ${DUMP:+True}
DumpAudioSilent = True
[Interface]
ConfirmStop = False
UsePanicHandlers = False
[Movie]
DumpFrames = ${DUMP:+True}
DumpFramesSilent = True
INI
cat > "$OUT/Config/GFX.ini" <<INI
[Settings]
DumpFramesAsImages = True
[Hacks]
EFBAccessEnable = True
XFBToTextureEnable = False
INI
cat > "$OUT/Config/Logger.ini" <<INI
[Options]
WriteToFile = True
Verbosity = 4
[Logs]
BOOT = True
CORE = True
OSREPORT = True
OSREPORT_HLE = True
IOS_ES = True
INI

LOG=$OUT/Logs/dolphin.log
"$DOLPHIN" -u "$OUT" -b -e "$DOL" > "$OUT/stdout.log" 2>&1 &
PID=$!
trap 'kill -9 $PID 2>/dev/null || true' EXIT

waitFor() { # <text in the log> <seconds>
    for _ in $(seq $(($2 * 5))); do
        grep -aq "$1" "$LOG" 2>/dev/null && return
        kill -0 $PID 2>/dev/null || break
        sleep 0.2
    done
    grep -aq "$1" "$LOG" 2>/dev/null
}

if ! waitFor "MLTEST done" 90; then
    grep -ao 'MLTEST FAIL.*' "$LOG" || true
    echo "FAIL: stopped during $(grep -ao 'MLTEST run .*' "$LOG" | tail -1 | cut -c12-) (log in $LOG)"
    exit 1
fi
grep -ao 'MLTEST FAIL.*' "$LOG" || true
grep -ao 'MLTEST done.*' "$LOG"
# Dolphin either quits, or logs that it was asked for the Wii menu, which isn't installed
waitFor "titleID: 0000000100000002" 20 || ! kill -0 $PID 2>/dev/null || { echo "FAIL: ML_Exit doesn't exit"; exit 1; }
echo "ok: exits"
! grep -aq 'MLTEST FAIL' "$LOG"
