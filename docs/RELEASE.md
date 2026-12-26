# Classic Layout 0.1.0

A classic X11 desktop for Arch Linux, shipped as a source kit. Choose a complete
MLVWM session, the standalone GTK Dock, or individual panel tools.

- Classic window frames, 26 px menu bar, workspace switching, tiling and fullscreen.
- Adjustable Dock with magnification, live application indicators and optional local blur.
- XDG application catalog, four workspaces, tray, battery detection and clock.
- Versioned user installs with dry-run planning, verification, rollback and removal.

Start with the [English guide](../README.md) or [中文安装指南](README.zh-CN.md).
Install upstream prerequisites first. Full mode requires the separate MLVWM 0.9.4
release tarball. Verify the downloaded archive with the accompanying SHA256SUMS.

## Test scope and limitations

Tested in temporary user directories on Arch Linux using Xvfb at 1366×768 and
1024×768. The tests exercise workspace switching, half-screen tiling, the settings
window, the standalone installation profiles and recovery from an invalid source
archive. Physical multi-monitor hardware and other distributions remain unverified.
The Dock settings and some menu labels are in Chinese. X11 only. No ISO, automatic
login, audio services, system file replacement or personal dotfile collection.

## 中文摘要

首版提供完整会话、独立 Dock 和按需安装。先安装依赖，完整模式另需上游源码包。
已验证两个分辨率下的虚拟 X11 会话、窗口贴靠、工作区切换、设置面板和安装回滚。
实体多显示器与其他发行版尚未验证。本版不包含系统镜像、音频服务或私人配置。
