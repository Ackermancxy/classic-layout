# Classic Layout 安装指南

[展示图](../README.md) · [English](README.en.md) · [发行说明](RELEASE.md) · [上游署名](../NOTICE.md)

这是给 Arch Linux 与 X11 使用的经典桌面布局。你可以只安装 Dock，也可以把整套桌面作为独立会话试用。安装器只在当前用户目录写入项目文件，保留原来的窗口管理器、登录方式和启动配置。

![独立测试桌面，展示顶部菜单、工作区、托盘、电池、时钟与 Dock](desktop.png)

图中的电量和顶栏时间是演示值。程序图标取决于目标电脑安装的主题。

## 先选安装范围

| 目标 | 选择 |
| --- | --- |
| 已有 X11 桌面，只要 Dock 和设置面板 | 方案一，`dock` |
| 需要标题栏、菜单、四个工作区、分屏、Dock 和状态栏 | 方案二，`full` |
| 已装 MLVWM，希望自己搭配顶栏 | 方案三，`panel` 或指定组件 |
| 自选完整会话里的组件 | 例如 `wm,dock,clock,spaces`，不装托盘和电池 |

在下载并解压的项目根目录打开终端。下列 `pacman -Syu` 命令会连同 Arch 系统一起更新，确认软件包列表后再继续。所有 `./layout` 命令都用普通用户运行。

## 方案一　只装 Dock

先安装系统提供的 GTK、Python 与 X11 工具。在已有 X11 桌面执行：

```sh
sudo pacman -Syu --needed python python-gobject python-cairo python-pillow gtk3 \
  glib2 xorg-xprop xdotool adwaita-icon-theme noto-fonts-cjk
./layout check --profile dock
./layout install --profile dock
"$HOME/.local/share/classic-layout/current/bin/macdock"
```

右键 Dock 打开设置，调整尺寸、放大、阴影、自动隐藏、停靠方向和固定应用。拖动固定项可重新排序。要在已有桌面自启动，将最后一条启动命令加入你自己的会话。停止时运行：

```sh
"$HOME/.local/share/classic-layout/current/bin/macdock" --kill
```

需要透明效果时先安装并运行 X11 合成器，例如 picom。没有合成器也可以使用实色 Dock。

## 方案二　完整桌面

先准备能正常运行 Xorg 的 Arch Linux 系统和普通账户。安装上游依赖：

```sh
sudo pacman -Syu --needed base-devel imake patch pkgconf curl xorg-server \
  xorg-xinit xorg-xauth xorg-xsetroot xorg-xprop xorg-xwininfo xorg-xrandr \
  xorg-fonts-misc xorg-fonts-75dpi xorg-fonts-100dpi xterm xdotool xdg-utils \
  libx11 libxpm libxmu libxt libxrandr libxcomposite libxext glib2 dbus \
  gtk3 python python-gobject python-cairo python-pillow adwaita-icon-theme \
  noto-fonts-cjk stalonetray
```

按需先安装以下软件，项目只负责调用和适配。

| 上游软件 | 功能 | 未安装时 |
| --- | --- | --- |
| picom | 使用 xrender 合成，支持透明和阴影 | 使用实色背景，已有合成器继续工作 |
| hsetroot | 设置纯色背景 | 改用 xsetroot |
| snixembed | 将部分 StatusNotifier 图标桥接到 X11 托盘 | 仅提供传统托盘 |
| PCManFM 或其他文件管理器 | 由系统默认应用打开主目录 | Files 入口需要有效的目录处理程序 |
| GTK 图标、光标主题和字体 | 控制 Dock 图标与设置窗口外观 | 使用系统现有主题 |

**窗口管理器需要上游源码。** 从 [MLVWM 0.9.4 发行页](https://github.com/morgant/mlvwm/releases/tag/0.9.4) 下载指定附件。GitHub 自动生成的 Source code 压缩包内容与它不同。已有普通版 MLVWM 也需要本步骤，贴靠、工作区和窗口行为涉及 C 源码。

```sh
curl -fL -o mlvwm-0.9.4.tar.gz https://github.com/morgant/mlvwm/releases/download/0.9.4/mlvwm-0.9.4.tar.gz
./layout check --profile full
./layout plan --profile full
./layout install --profile full --source ./mlvwm-0.9.4.tar.gz
./layout verify
```

`check` 检查依赖，`plan` 只列变更。安装时先校验 SHA-256，再在临时目录应用补丁并编译。构建成功后才切换版本，不覆盖系统原版程序。

保存工作，退出原图形会话，登录可用的纯文本终端后运行：

```sh
startx "$HOME/.local/share/classic-layout/current/bin/classic-session"
```

退出前保存工作，选择 **Desktop → End Session**。启动器不会修改 `.xinitrc`、自动登录或系统服务。在启动命令末尾可以添加以下参数：

- `--seconds` 显示秒数。`--hot-corner` 在左上角停留约半秒打开工作区概览。
- `--no-dock`、`--no-battery`、`--no-tray` 可分别隐藏对应组件。
- `--no-compositor` 禁止会话自行启动 picom。已运行的合成器不受影响。

## 方案三　已有 MLVWM，按需添加组件

例如只需要时钟和电池，先安装可用的 MLVWM，以及 `gcc pkgconf libx11 python`，再执行：

```sh
./layout install --profile clock,battery
export PATH="$HOME/.local/share/classic-layout/current/bin:$PATH"
mlvwm-battery --probe && echo "检测到电池"
```

将上面的 PATH 设置放在你自己的 X11 启动脚本中、启动 MLVWM 之前。把以下声明加入 MLVWM 配置的 `MenuBar default` 之前。组件从右向左排列，没有电池就省略第二行。

```text
Swallow "mlvwm-clock" Action Exec "mlvwm-clock" exec mlvwm-clock -strftime '%m/%d %H:%M'
Swallow "mlvwm-battery" Action Exec "mlvwm-battery" exec mlvwm-battery
```

还需要工作区、托盘、应用目录时，先安装方案二的 GTK、Python、X11 相关依赖和 stalonetray，再运行 `./layout install --profile panel`。在上面同一位置继续追加：

```text
Swallow "stalonetray" Action Exec "stalonetray" exec classic-tray
Swallow "mlvwm-spaces" Action Exec "mlvwm-spaces" exec mlvwm-spaces panel
```

同一显示器只能有一个托盘管理器。工作区组件依赖 EWMH 和四桌面配置，切勿再从启动脚本重复启动。原版缺少相应功能时请使用方案二。手动集成时项目不会自动接管其他配置，需自行维护这些入口。

## 使用左侧玻璃 Dock 预设

默认 Dock 位于底部。[左侧玻璃预设](../presets/left-glass.json)采用 44 像素图标、浅色半透明底和高光边缘。透明效果需要合成器，背景取样保持关闭。

先退出项目会话或停止独立 Dock。首次配置时，在最新仓库根目录运行下列命令。若使用原始 0.1.0 压缩包，请先[单独下载预设](https://raw.githubusercontent.com/Ackermancxy/classic-layout/main/presets/left-glass.json)，将它放在项目的 `presets/left-glass.json`。

```sh
mkdir -p "$HOME/.config/classic-layout"
cp -i presets/left-glass.json "$HOME/.config/classic-layout/dock.json"
```

若提示文件已存在，请选择不覆盖，手动把所需外观字段合并到原有 JSON，保留 `items` 中的固定应用。重新启动会话或 Dock 后生效。

## 常用快捷键

| 快捷键 | 功能 |
| --- | --- |
| Super + 回车 / 空格 | 终端 / 应用列表 |
| Super + 1 至 4 | 切换工作区 |
| Super + Shift + 1 至 4 | 将当前窗口移到指定工作区 |
| Super + 左 / 右 | 左右分屏 |
| Super + 上 / 下 | 铺满工作区 / 还原 |
| Super + Shift + 左 / 右 | 左右三分之一 |
| Super + W / M | 关闭 / 收起 |
| Alt + Tab / F11 | 切换窗口 / 全屏 |

## 更新、回滚与卸载

先退出项目会话或停止独立 Dock。更新时进入新版源码目录，运行对应命令。

```sh
# 完整会话更新，需提供上游原包
./layout update --source ./mlvwm-0.9.4.tar.gz
# 检查当前安装的文件是否完整
./layout verify
```

无窗口管理器的配置只需 `./layout update`。省略 `--profile` 会沿用当前组件，指定它会把整套选择替换成新列表。`./layout rollback` 可切换最近两个版本。`./layout uninstall` 会先检查文件清单，再删除项目管理的版本。若手动改过安装文件，卸载会暂停，请先备份改动。手动加入的启动项需自行移除。

- Dock 偏好保存在 `~/.config/classic-layout/dock.json`，卸载后保留。排查设置窗口错误时查看 `~/.cache/classic-layout/gui.log`，对外反馈前检查内容。
- 顶栏缺字时检查 Xorg 位图字体，中文缺字时安装 CJK 字体，随后重启 X 会话。托盘异常时可用 `--no-tray` 先验证其他部分。
- 校验失败请重新下载指定附件。安装器不会自行联网下载软件、导入旧桌面目录或收集遥测。
- 系统托盘在本地读取图标像素，工作区概览读取窗口标题，Dock 根据本机应用和窗口状态匹配图标。**玻璃背景取样默认关闭**。开启后仅在自动隐藏和合成都生效时读取 Dock 背后的窄条画面，在内存中模糊处理，不写入截图文件。
- 首版在 Arch Linux 的两个虚拟 X11 分辨率下验证。实体多显示器和其他发行版仍待验证。完整测试命令见英文安装指南。

项目原创部分采用 [MIT 许可证](../LICENSE)，MLVWM 等上游代码保留[原始版权声明](../NOTICE.md)。
