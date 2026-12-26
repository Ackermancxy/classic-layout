# Classic Layout 0.1.1

[中文安装指南](README.zh-CN.md) · [English installation guide](README.en.md) · [展示图 / Gallery](../README.md)

本次发行包新增左侧玻璃 Dock 预设、完整中英文安装指南和四张展示图。安装或更新 Dock 时会同时安装预设文件，保留当前布局和固定应用。

This Arch Linux X11 release includes the Left Glass Dock preset, full Chinese and English guides, and four screenshots. Installing or updating the Dock now installs the preset alongside it, leaving your active layout and pinned apps intact.

![默认底部 Dock 和窗口菜单 / Default bottom Dock and Window menu](desktop.png)

## 桌面功能 · Desktop features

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

按照安装指南可切换为左侧布局。截图使用演示数据，背景取样默认关闭。

Follow the installation guide to switch to the left layout. Screenshots use sample data. Background sampling is off by default.

## 安装与验证 · Installation and testing

下载源码包和 SHA256SUMS，在下载目录运行以下命令。按指南先安装上游依赖，完整会话另需 MLVWM 0.9.4 上游源码包。

Download the source kit and SHA256SUMS. Run the command below in your download directory. Install the prerequisites in the guide first. The full session also needs the upstream MLVWM 0.9.4 archive.

```sh
sha256sum -c SHA256SUMS
```

已在 Arch Linux 的 1366×768 和 1024×768 虚拟 X11 会话验证工作区切换、窗口左侧贴靠、Dock 设置和安装回滚。实体多显示器与其他发行版尚未验证。设置面板和部分菜单为中文。

Tested on Arch Linux under Xvfb at 1366×768 and 1024×768, including workspace switching, left tiling, Dock settings and rollback. Physical multi-monitor setups and other distributions remain unverified. The settings panel and some menus use Chinese labels.
