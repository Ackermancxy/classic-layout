# Classic Layout · Installation guide

[Gallery](../README.md) · [中文安装指南](README.zh-CN.md) · [Release notes](RELEASE.md) · [Upstream notices](../NOTICE.md)

A classic desktop for **Arch Linux on X11**. Install a full MLVWM session, add a
magnifying Dock to your existing X11 desktop, or pick individual menu bar tools.
Everything installs under your own home directory. Your current session stays in place.

![Classic Layout showing an open Window menu, four desktops, terminal, clock and Dock](desktop.png)

*Isolated demo with sample panel readings. Icons depend on the installed theme.
The settings UI and parts of the app catalog use Chinese labels.*

## Choose an installation

Run these commands from an extracted release or a checkout of this repository.
Use an ordinary user for every `./layout` command. The package commands below
perform an Arch system upgrade. Review the transaction before confirming it.

| Goal | Profile | What you get |
| --- | --- | --- |
| Entire desktop | `full` | Patched MLVWM, Dock, menu, workspaces, tray, battery and clock |
| Existing X11 desktop | `dock` | Dock, settings and app catalog |
| Existing MLVWM | `panel` | Individual widgets and XDG app catalog for manual integration |
| Custom build | e.g. `wm,clock,spaces` | Only the requested modules plus required helpers |

### Option A · Just the Dock

Install GTK and Python prerequisites first, then start the Dock from your X11 session.

```sh
sudo pacman -Syu --needed python python-gobject python-cairo python-pillow gtk3 \
  glib2 xorg-xprop xdotool adwaita-icon-theme noto-fonts-cjk
./layout check --profile dock
./layout install --profile dock
"$HOME/.local/share/classic-layout/current/bin/macdock"
```

Right-click the Dock to open settings. Drag pinned icons to reorder. Run
`macdock --kill` from the same installation to stop it. Use a compositor such as
picom if you want transparency. Without one the Dock draws a solid background.

### Option B · Complete desktop

Start from an existing Arch installation with a working Xorg driver and a regular
user account. Install the upstream libraries, X11 tools and build tools first.

```sh
sudo pacman -Syu --needed base-devel imake patch pkgconf curl xorg-server \
  xorg-xinit xorg-xauth xorg-xsetroot xorg-xprop xorg-xwininfo xorg-xrandr \
  xorg-fonts-misc xorg-fonts-75dpi xorg-fonts-100dpi xterm xdotool xdg-utils \
  libx11 libxpm libxmu libxt libxrandr libxcomposite libxext glib2 dbus \
  gtk3 python python-gobject python-cairo python-pillow adwaita-icon-theme \
  noto-fonts-cjk stalonetray
```

Optional extras include `picom` for compositing, `hsetroot` for a solid background,
`snixembed` for StatusNotifier icons and `pcmanfm` for file browsing. The Files
command uses your system's default directory handler. Install only what you use.

Get the [MLVWM 0.9.4 release archive](https://github.com/morgant/mlvwm/releases/tag/0.9.4).
Choose the named asset, not the auto-generated GitHub source snapshot. The installer
checks its SHA-256, applies the window-management patch and compiles a private copy.
A stock binary alone cannot supply the custom tiling and workspace actions.

```sh
curl -fL -o mlvwm-0.9.4.tar.gz https://github.com/morgant/mlvwm/releases/download/0.9.4/mlvwm-0.9.4.tar.gz
./layout check --profile full
./layout plan --profile full
./layout install --profile full --source ./mlvwm-0.9.4.tar.gz
./layout verify
```

From a free text console with **no active graphical session on that seat**, run:

```sh
startx "$HOME/.local/share/classic-layout/current/bin/classic-session"
```

Save work before choosing **Desktop → End Session**. The installer does not edit
`.xinitrc`, login files, system services or the default display manager. For extra
flags, append `--hot-corner` (top-left dwell for overview), `--seconds`,
`--no-battery`, `--no-tray`, `--no-dock` or `--no-compositor` to the client command.
An existing compositor or tray is left alone. The battery slot is skipped when
there is no readable battery at startup.

### Option C · Add tools to existing MLVWM

Install the relevant prerequisites from Option B, including the upstream MLVWM
of your choice. For only the two Xlib indicators, install `gcc pkgconf libx11 python`.
The `panel` profile adds GTK, tray and app dependencies. No WM archive is needed
unless the profile includes `wm`.

```sh
./layout install --profile clock,battery
export PATH="$HOME/.local/share/classic-layout/current/bin:$PATH"
mlvwm-battery --probe && echo "Battery detected"
```

Keep the PATH addition in your X11 startup script **before** MLVWM. Add the
following lines before `MenuBar default` in your own MLVWM config. Omit the battery
line if the probe fails. Declare rightmost items first. Do not start a second copy.

```text
Swallow "mlvwm-clock" Action Exec "mlvwm-clock" exec mlvwm-clock -strftime '%m/%d %H:%M'
Swallow "mlvwm-battery" Action Exec "mlvwm-battery" exec mlvwm-battery
```

For the tray and spaces use `--profile panel`, then optionally append the lines
below in the same block. Spaces assumes four workspaces and EWMH support. If
the WM lacks these extensions, use Option B. Ensure only one tray owns the display.

```text
Swallow "stalonetray" Action Exec "stalonetray" exec classic-tray
Swallow "mlvwm-spaces" Action Exec "mlvwm-spaces" exec mlvwm-spaces panel
```

## Left Glass preset

The default Dock sits at the bottom. The [Left Glass preset](../presets/left-glass.json)
moves it to the left, sets the icons to 44 px and uses a translucent rim. Start
a compositor for transparency. Background sampling stays off.

Exit the session or stop the Dock. For a fresh setup, run the following from
the current checkout. If you downloaded the original 0.1.0 archive, get the
[separate preset](https://raw.githubusercontent.com/Ackermancxy/classic-layout/main/presets/left-glass.json)
and save it under `presets/left-glass.json` first.

```sh
mkdir -p "$HOME/.config/classic-layout"
cp -i presets/left-glass.json "$HOME/.config/classic-layout/dock.json"
```

If the file already exists, decline replacement to keep your pins. Merge only
the appearance fields you want into the existing JSON, leaving `items` untouched.
Restart the session or Dock to see the result.

## Daily use

| Shortcut | Action |
| --- | --- |
| Super + Return / Space | Terminal / application catalog |
| Super + 1–4 | Switch workspace |
| Super + Shift + 1–4 | Send focused window to a workspace |
| Super + Left / Right | Tile left / right |
| Super + Up / Down | Fill work area / restore |
| Super + Shift + Left / Right | Tile in thirds |
| Super + W / M | Close / minimize |
| Alt + Tab / F11 | Cycle windows / fullscreen |

The [menu template](../config/menu) lists every binding. The app catalog uses local
XDG desktop entries. The Dock starts with available common launchers. Settings
are saved in `~/.config/classic-layout/dock.json`. The GTK icon theme provides
icons; install and select your preferred theme separately. No wallpaper or
proprietary theme pack is required.

## Updates, removal and troubleshooting

Exit the session or stop the standalone Dock first. From the new extracted release:

```sh
./layout update --source ./mlvwm-0.9.4.tar.gz
./layout verify
```

Use `./layout update` alone for profiles without the WM. A supplied profile
replaces the active selection. Omit the profile to keep your selection.
`./layout rollback` switches between the last two installations.
`./layout uninstall` removes tracked versions and retains Dock preferences.
Changes inside a managed version stop removal so you can back them up first.
Remove any manual startup entries from Option C yourself.

- Missing fonts or labels? Check Xorg bitmap fonts and a CJK font. Restart X after installing them.
- No tray? Check for another tray owner. Try `--no-tray` to isolate the issue.
- Source check failed? Use the named upstream archive. Never skip checksum verification.
- For headless integration tests, add `xorg-server-xvfb` and run `tests/install.sh ./mlvwm-0.9.4.tar.gz` and `tests/session.sh ./mlvwm-0.9.4.tar.gz` as a normal user.

## Privacy and licensing

No telemetry, credential import or background updater. The Dock reads local window
metadata and icons, the workspace overview lists windows, and the tray helper
renders embedded icon pixels. Optional **玻璃背景取样** is off by default. When
enabled together with auto-hide and compositing, it samples the strip behind the
Dock in memory. It does not save screenshots. Dock settings and GUI diagnostics
under `~/.cache/classic-layout` remain local. Review logs before sharing them.

Original project work is [MIT licensed](../LICENSE). Upstream MLVWM and patch
context retain their own [notices](../NOTICE.md). This is a source release for X11.
Physical multi-monitor layouts and other distributions have not been validated.
