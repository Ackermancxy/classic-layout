# Classic Layout 0.1.0

[中文安装指南](README.zh-CN.md) · [English installation guide](README.en.md) · [展示图 / Gallery](../README.md)

面向 Arch Linux 和 X11 的经典桌面布局。可以安装完整 MLVWM 会话，也可以只选 Dock、应用菜单或顶栏组件。

A classic desktop for Arch Linux on X11. Install a complete MLVWM session or pick the Dock, app catalog and panel components you need.

![默认底部 Dock 和窗口菜单 / Default bottom Dock and Window menu](desktop.png)

## 首版功能 · First release

| 中文 | English |
| --- | --- |
| 经典标题栏、26 像素菜单栏、贴靠与全屏 | Classic window frames, a 26 px menu bar, tiling and fullscreen |
| 可调整的 Dock，支持悬停放大、自动隐藏与运行指示 | Adjustable Dock with hover magnification, auto-hide and running indicators |
| 四个工作区、系统托盘、自动检测电池和时钟 | Four workspaces, system tray, battery detection and clock |
| 用户目录安装、预览变更、校验、回滚和卸载 | Per-user installation with a dry run, verification, rollback and removal |

![工作区概览 / Workspace overview](workspaces.png)

## 可选外观 · Optional Left Glass preset

![左侧半透明 Dock / Translucent Dock on the left](left-glass.png)

[左侧玻璃预设 / Left Glass JSON](../presets/left-glass.json) · [设置面板 / Settings screenshot](dock-settings.png)

该预设与 0.1.0 兼容，单独提供，未改动原始发行包。截图使用演示数据，背景取样默认关闭。

This preset works with 0.1.0 and is available separately. The original release archive is unchanged. Screenshots use sample data. Background sampling is off by default.

## 安装与验证 · Installation and testing

下载源码包和 SHA256SUMS，在下载目录运行以下命令。按指南先安装上游依赖，完整会话另需 MLVWM 0.9.4 上游源码包。

Download the source kit and SHA256SUMS. Run the command below in your download directory. Install the prerequisites in the guide first. The full session also needs the upstream MLVWM 0.9.4 archive.

```sh
sha256sum -c SHA256SUMS
```

已在 Arch Linux 的 1366×768 和 1024×768 虚拟 X11 会话验证工作区切换、窗口左侧贴靠、Dock 设置和安装回滚。实体多显示器与其他发行版尚未验证。设置面板和部分菜单为中文。

Tested on Arch Linux under Xvfb at 1366×768 and 1024×768, including workspace switching, left tiling, Dock settings and rollback. Physical multi-monitor setups and other distributions remain unverified. The settings panel and some menus use Chinese labels.
