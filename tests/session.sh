#!/bin/bash
# Launch a new X server with a fresh home and a private session bus.
set -euo pipefail
tarball=$(realpath "${1:?Supply the upstream release archive}")
tmp=$(mktemp -d)
server=
cleanup() {
    if [[ -n $server ]]; then kill "$server" 2>/dev/null || true; wait "$server" || true; fi
    rm -r -- "$tmp"
}
trap cleanup EXIT
export HOME="$tmp" XDG_RUNTIME_DIR="$tmp/run" XDG_CONFIG_HOME="$tmp/.config" XDG_CACHE_HOME="$tmp/.cache"
export XDG_DATA_HOME="$tmp/.local/share" XDG_DATA_DIRS=/usr/share PATH=/usr/bin LANG=C.UTF-8
export GIO_USE_VFS=local GIO_USE_VOLUME_MONITOR=unix NO_AT_BRIDGE=1
unset XAUTHORITY SESSION_MANAGER DBUS_SESSION_BUS_ADDRESS GTK_MODULES DISPLAY
mkdir -m700 "$XDG_RUNTIME_DIR"
./layout install --source "$tarball"
bin="$XDG_DATA_HOME/classic-layout/current/bin"
for mode in full minimal; do
    flags=(--hot-corner --seconds)
    size=1366x768
    if [[ $mode == minimal ]]; then
        flags=(--no-battery --no-tray --no-compositor)
        size=1024x768
    fi
    : > "$tmp/display"
    Xvfb -noreset -displayfd 3 -screen 0 "${size}x24" -nolisten tcp 3>"$tmp/display" &
    server=$!
    for i in {1..60}; do [[ -s $tmp/display ]] && break; sleep .05; done
    [[ $(cat "$tmp/display") =~ ^[0-9]+$ ]]
    export DISPLAY=:$(cat "$tmp/display")
    dbus-run-session -- "$bin/classic-session" "${flags[@]}" > "$tmp/log" 2>&1 &
    runner=$!
    for i in {1..100}; do
        if xdotool search --onlyvisible --class '^Macdock$' >/dev/null; then break; fi
        sleep .15
    done
    trap 'tail -20 "$tmp/log"' ERR
    xprop -root _NET_NUMBER_OF_DESKTOPS | grep '= 4$'
    xwininfo -root -tree > "$tmp/tree"
    grep -q '"Macdock"' "$tmp/tree"
    grep -q '"mlvwm-clock".*+1$' "$tmp/tree"
    grep -q '"MlvwmSpaces".*+1$' "$tmp/tree"
    if [[ $mode == full ]]; then
        grep -q '"stalonetray".*+1$' "$tmp/tree"
        if "$bin/mlvwm-battery" --probe; then grep -q '"mlvwm-battery".*+1$' "$tmp/tree"; fi
    else
        ! grep -E '"(stalonetray|mlvwm-battery)"' "$tmp/tree" || exit 1
    fi
    "$bin/mlvwm-app-menu" --list > "$tmp/catalog"
    test -s "$tmp/catalog"
    xterm -title LayoutTest -geometry 50x10 -e sleep 15 &
    term=$!
    wid=$(timeout 5 xdotool search --sync --onlyvisible --name '^LayoutTest$' | head -1)
    sleep .35
    xdotool windowactivate "$wid"
    xdotool key super+Left
    sleep .4
    width=$(xwininfo -id "$wid" | awk '/Width:/{print $2}')
    (( width > 450 && width < 700 ))
    kill "$term"
    xdotool set_desktop 2
    sleep .4
    xprop -root _NET_CURRENT_DESKTOP | grep '= 2$'
    xdotool set_desktop 0
    "$bin/macdock-gui" >> "$tmp/log" 2>&1 &
    gui=$!
    sleep 1.3
    kill -0 "$gui"
    kill "$gui"
    "$bin/classic-session" --print-menu --no-battery --no-tray > "$tmp/preview"
    if grep -qE 'stalonetray|mlvwm-battery' "$tmp/preview"; then exit 1; fi
    "$bin/macdock" --dump | grep '"glass_sampling": false'
    if grep -E 'Traceback|Configuration Error' "$tmp/log"; then exit 1; fi
    trap - ERR
    kill "$server"; wait "$server" || true; server=
    wait "$runner" || true
    echo "PASS: $mode X11 session at $size"
done
