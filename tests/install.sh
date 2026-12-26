#!/bin/bash
# Exercise the lifecycle with a disposable home. Run from the repository root.
set -euo pipefail
tarball=$(realpath "${1:?Supply the upstream release archive}")
tmp=$(mktemp -d)
trap 'rm -r -- "$tmp"' EXIT
export HOME="$tmp" XDG_CONFIG_HOME="$tmp/.config"
base="$HOME/.local/share/classic-layout"
echo untouched > "$HOME/.xinitrc"
./layout plan
test ! -e "$base"
mkdir -p "$HOME/.config/classic-layout"
echo '{"items":[],"position":"right"}' > "$HOME/.config/classic-layout/dock.json"
./layout install --profile dock
cmp presets/left-glass.json "$base/current/presets/left-glass.json"
grep -q '"position":"right"' "$HOME/.config/classic-layout/dock.json"
./layout verify
test ! -e "$base/current/bin/mlvwm"
./layout install --profile dock | grep 'Already current'
if ./layout update --profile full --source README.md > "$tmp/failure" 2>&1; then exit 1; fi
./layout verify
test ! -e "$base/current/bin/mlvwm"
./layout update --profile panel
test -x "$base/current/bin/mlvwm-spaces"
./layout update --profile full --source "$tarball"
./layout verify
./layout rollback
test ! -e "$base/current/bin/mlvwm"
./layout rollback
test -x "$base/current/bin/mlvwm"
echo protect > "$base/current/custom"
if ./layout uninstall; then exit 1; fi
grep -q protect "$base/current/custom"
unlink "$base/current/custom"
./layout uninstall
test ! -e "$base/current"
grep -qx untouched "$HOME/.xinitrc"
echo "PASS: isolated install, update, integrity checks, rollback, uninstall"
# Simulate a desktop with no battery, then add a battery with a non-standard name.
mkdir "$tmp/power"
sed "s@/sys/class/power_supply@$tmp/power@g" src/mlvwm-battery.c > "$tmp/probe.c"
gcc "$tmp/probe.c" -lX11 -o "$tmp/probe"
if "$tmp/probe" --probe; then exit 1; fi
mkdir "$tmp/power/BAT9"
echo Battery > "$tmp/power/BAT9/type"
echo 86 > "$tmp/power/BAT9/capacity"
"$tmp/probe" --probe
echo "PASS: battery discovery and no-battery fallback"
