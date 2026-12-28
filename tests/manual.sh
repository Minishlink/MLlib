#!/bin/bash
# Drives the manual tests in Dolphin, with its own settings folder. See tests/manual/README.md
#   tests/manual.sh start               start tests/manual/manual.dol, and wait for its menu. The SD card is kept
#   tests/manual.sh press <button>...   A B HOME PLUS MINUS ONE TWO UP DOWN LEFT RIGHT, on Wiimote 1
#   tests/manual.sh hold|release <button>
#   tests/manual.sh shot                take a picture, and show its path
#   tests/manual.sh log                 what the program reported
#   tests/manual.sh stop
# PAL=1 starts at 50 Hz, and RATIO=4:3 for this kind of TV. SOUND=1 plays the sound, which is always saved in tests/build/manual/Dump/Audio
set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
DOLPHIN=${DOLPHIN:-/Applications/Dolphin.app/Contents/MacOS/Dolphin}
OUT=$ROOT/tests/build/manual
DOL=$ROOT/tests/manual/manual.dol
LOG=$OUT/Logs/dolphin.log
FRAMES=$OUT/Dump/Frames
PIPE=$OUT/Pipes/mllib

isRunning() {
    [ -f "$OUT/pid" ] && ps -p "$(cat "$OUT/pid")" -o command= 2>/dev/null | grep -qF -- "-u $OUT "
}

send() {
    isRunning || { echo "Dolphin isn't running: tests/manual.sh start"; exit 1; }
    # Unlike a redirection, fails instead of waiting forever if Dolphin has just closed
    perl -MFcntl -e 'sysopen(P, $ARGV[0], O_WRONLY | O_NONBLOCK) && syswrite(P, "$ARGV[1]\n") or exit 1' "$PIPE" "$1" \
        || { echo "Dolphin has closed"; exit 1; }
}

button() { # Names of the pipes of Dolphin
    case $1 in
        A|B) echo "$1";; ONE) echo X;; TWO) echo Y;; PLUS) echo R;; MINUS) echo L;; HOME) echo START;;
        UP|DOWN|LEFT|RIGHT) echo "D_$1";;
        *) echo "Unknown button: $1" >&2; exit 1;;
    esac
}

tap() {
    send "PRESS $1"
    sleep 0.15
    send "RELEASE $1"
    sleep 0.25
}

start() {
    [ -x "$DOLPHIN" ] || { echo "Dolphin not found at $DOLPHIN (set DOLPHIN=<path>)"; exit 1; }
    [ -f "$DOL" ] || { echo "Build it first: make -C tests manual"; exit 1; }
    ! isRunning || { echo "Already running: tests/manual.sh stop"; exit 1; }
    mkdir -p "$OUT/Config" "$OUT/Load/WiiSDSync" "$OUT/Pipes" "$OUT/Logs"
    rm -rf "$LOG" "$FRAMES"
    [ -p "$PIPE" ] || mkfifo "$PIPE"
    cat > "$OUT/Config/Dolphin.ini" <<INI
[Analytics]
Enabled = False
PermissionAsked = True
[AutoUpdate]
UpdateTrack =
[Core]
SIDevice0 = 0
WiiSDCard = True
WiiSDCardEnableFolderSync = True
WiiSDCardAllowWrites = True
FallbackRegion = $([ -n "${PAL:-}" ] && echo 2 || echo 1)
[Input]
BackgroundInput = True
[DSP]
$([ -n "${SOUND:-}" ] || echo "Backend = No Audio Output")
DumpAudio = True
DumpAudioSilent = True
[Movie]
DumpFrames = True
DumpFramesSilent = True
[Interface]
ConfirmStop = False
UsePanicHandlers = False
INI
    cat > "$OUT/Config/GFX.ini" <<'INI'
[Settings]
DumpFramesAsImages = True
[Hacks]
EFBAccessEnable = True
XFBToTextureEnable = False
INI
    cat > "$OUT/Config/WiimoteNew.ini" <<'INI'
[Wiimote1]
Source = 1
Device = Pipe/0/mllib
Extension/Attach MotionPlus = False
Buttons/A = `Button A`
Buttons/B = `Button B`
Buttons/1 = `Button X`
Buttons/2 = `Button Y`
Buttons/+ = `Button R`
Buttons/- = `Button L`
Buttons/Home = `Button START`
D-Pad/Up = `Button D_UP`
D-Pad/Down = `Button D_DOWN`
D-Pad/Left = `Button D_LEFT`
D-Pad/Right = `Button D_RIGHT`
Tilt/Left = 0.02 * timer(0.2)
INI
    cat > "$OUT/Config/Logger.ini" <<'INI'
[Options]
WriteToFile = True
Verbosity = 4
[Logs]
OSREPORT = True
OSREPORT_HLE = True
IOS_ES = True
INI
    nohup "$DOLPHIN" -u "$OUT" -C "SYSCONF.IPL.E60=$([ -n "${PAL:-}" ] && echo False || echo True)" \
        -C "SYSCONF.IPL.AR=$([ "${RATIO:-}" = 4:3 ] && echo 0 || echo 1)" -b -e "$DOL" > "$OUT/stdout.log" 2>&1 &
    echo $! > "$OUT/pid"
    for _ in $(seq 150); do
        grep -aqE 'MLMANUAL show' "$LOG" 2>/dev/null && { sleep 2; log; return; }
        isRunning || break
        sleep 0.2
    done
    echo "FAIL: it didn't start (log in $LOG)"
    exit 1
}

log() {
    grep -ao 'MLMANUAL.*' "$LOG" | cut -c10-
}

# Every frame is saved, because the hotkey of Dolphin for pictures only works when its window is in front
frames() { # Oldest first
    find "$FRAMES" -name '*.png' 2>/dev/null | sort -V
}

clearFrames() { # Except the last 10
    frames | awk '{ line[NR] = $0 } END { for (i = 1; i <= NR - 10; i++) print line[i] }' | tr '\n' '\0' | xargs -0 rm -f
}

shot() {
    local frame
    isRunning || { echo "Dolphin isn't running: tests/manual.sh start"; exit 1; }
    sleep 0.3
    frame=$(frames | tail -3 | head -1) # The last ones may not be complete
    [ -n "$frame" ] || { echo "FAIL: no picture"; exit 1; }
    mkdir -p "$OUT/pictures"
    cp "$frame" "$OUT/pictures/$(date +%H-%M-%S).png"
    find "$OUT/pictures" -name '*.png' | sort | tail -1
    clearFrames
}

# Not kill -9: Dolphin writes the SD card when it closes
stop() {
    isRunning || return 0
    kill "$(cat "$OUT/pid")"
    for _ in $(seq 50); do isRunning || return 0; sleep 0.2; done
    echo "FAIL: Dolphin doesn't close"
    exit 1
}

command=${1:-}
[ $# -eq 0 ] || shift
case $command in
    start) start;;
    press) for name in "$@"; do code=$(button "$name"); tap "$code"; done; clearFrames;;
    hold) code=$(button "$1"); send "PRESS $code";;
    release) code=$(button "$1"); send "RELEASE $code";;
    shot) shot;;
    log) log;;
    stop) stop;;
    *) sed -n '2,9p' "$0" | cut -c3-; exit 1;;
esac
