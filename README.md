# Classic Layout

**经典 Mac 风格的 Arch Linux 桌面** · **A classic Mac-style desktop for Arch Linux**

[中文安装指南](docs/README.zh-CN.md)　·　[English guide](docs/README.en.md)　·　[下载 / Download](https://github.com/Ackermancxy/classic-layout/releases/latest)

Classic Layout 把应用菜单、四个工作区和电池信息放在屏幕顶部，把常用应用留给 Dock。它基于 X11 和 MLVWM，可以作为独立会话运行，也可以只把 Dock 装到你现有的 X11 桌面。

Classic Layout puts menus, four workspaces and battery status at the top of your screen, with a Dock for the apps you use most. Start a separate MLVWM session or add just the Dock to your existing X11 desktop.

![左侧玻璃 Dock、经典标题栏与状态栏 / Left Glass Dock, classic window frames and status bar](docs/left-glass.png)

**左侧玻璃预设 / Left Glass**　44 px · [查看配置 / View preset](presets/left-glass.json)

## 两种布局 · Two layouts

左侧布局为文档和代码留出更多垂直空间。默认布局把 Dock 放在底部，适合左右并排打开窗口。两种布局都支持悬停放大和拖动排序。

Keep the Dock on the left for more vertical space, or use the default bottom layout for side-by-side windows. Both support hover magnification and drag-to-reorder.

![默认底部 Dock 与窗口菜单 / Default bottom Dock with the Window menu open](docs/desktop.png)

## 四个工作区 · Four workspaces

点击顶栏的方格按钮查看各桌面的窗口。选中窗口即可跳转，也可以把当前窗口直接移到另一个桌面。

Click the grid in the menu bar to see windows across all four desktops. Select a window to focus it, or send the active window to another desktop.

![工作区总览，桌面 2 已选中 / Workspace overview with desktop 2 selected](docs/workspaces.png)

## 自定义 Dock · Customize the Dock

<table>
<tr>
<td width="50%"><img src="docs/dock-settings.png" alt="Dock 固定应用和尺寸设置 / Pinned apps and size controls"></td>
<td valign="top">

**固定应用 · Pin apps**

右键打开设置，从本机应用列表添加常用程序，拖动图标调整顺序。

Right-click to open settings. Add installed apps and drag their icons into place.

**外观与动画 · Appearance and motion**

调整图标尺寸、间距、阴影和放大动画，选择左侧、右侧或底部停靠。

Adjust icon size, spacing, shadows and hover animation. Dock on the left, right or bottom.

**隐私 · Privacy**

玻璃背景取样默认关闭。启用后只在内存中处理 Dock 背后的窄条画面。

Background sampling is off by default. When enabled, it processes only the strip behind the Dock in memory.

</td>
</tr>
</table>

## 选择安装方式 · Choose your setup

| 选项 / Profile | 适合 | Best for |
| --- | --- | --- |
| `full` | 完整桌面，含窗口贴靠、菜单栏和 Dock | A separate session with tiling, menus and the Dock |
| `dock` | 保留已有 X11 桌面，只安装 Dock 和应用菜单 | Adding the Dock and app catalog to your current desktop |
| `panel` | 已有 MLVWM，按需添加顶栏组件 | Integrating individual panel tools into MLVWM |

先按[中文指南](docs/README.zh-CN.md)安装上游依赖，再选择组件。完整会话需要 MLVWM 0.9.4 源码包。安装器在用户目录中构建，保留原有登录配置。

Follow the [English guide](docs/README.en.md) to install prerequisites and choose a profile. The full session builds from the upstream MLVWM 0.9.4 archive in your home directory and preserves your login configuration.

> 展示图来自隔离测试桌面，电量、顶栏时间与窗口标题使用示例数据。设置面板及部分菜单为中文。
>
> Screenshots use an isolated session with sample battery readings, panel time and window titles. The settings panel and some menus use Chinese labels.

[版本说明 / Release notes](docs/RELEASE.md) · [MIT](LICENSE) · [上游署名 / Upstream notices](NOTICE.md)
