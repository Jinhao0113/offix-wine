# offix-wine

**`offix-wine`**（分支 `office-2024`，基于上游 Wine `wine-12.0-rc3`）是为 [Offix](https://github.com/Jinhao0113/offix) 维护的 WoW64 Wine 分支，用于在现代 Linux 桌面上运行 **Microsoft Office Home 2024（Word、Excel、PowerPoint）** 以及更多 Win32 桌面与科研软件（已实测通过 **OriginPro 2027** `page.aa=1` 抗锯齿 GDI+/EMF+ 实时渲染与 PNG 导出）。

全部改动均以干净的 Git 提交直接维护在 `wine-12.0-rc3` 之上（无外部 `.patch` 队列、无二进制字节补丁、无转发 shim）。

- 英文 README：[../README.md](../README.md)
- 详细技术变更清单：[CHANGES-OFFIX.md](CHANGES-OFFIX.md)
- 许可证：GNU LGPL-2.1-or-later（[../LICENSE](../LICENSE)、[../COPYING.LIB](../COPYING.LIB)）

## 相对上游 Wine 12.0-rc3 的核心改进

- **原生 Wayland 显示驱动（`winewayland.drv`）**：
  - 默认图形驱动顺序调整为 `mac,wayland,x11`（`programs/explorer/desktop.c`）。
  - 支持 Win32 子窗口 `client_surface` 与弹出菜单 `wl_subsurface` Z 序重排（配合 `server/window.c` 修复 Excel 网格、Ribbon 下拉框及分层子窗口裁剪与叠放顺序）、指针进出时的光标恢复、模态窗口 `xdg_toplevel_set_parent`、无边框 Office 外框裁剪（`dwmapi`）及最大化/还原几何同步。
  - 支持按应用映射 `app_id`、通过 `zxdg_exporter_v2` 导出句柄供 `xdg-desktop-portal` 原生文件对话框挂载父窗口（`comdlg32/host_dialog.c`）、`xdg_activation_v1` 窗口激活、分数/整数 HiDPI（`wp_fractional_scale_v1` + `wp_viewporter`）、`zwp_text_input_v3` 输入法与 `msctf` TSF 光标跟随、无头/DPMS 输出回退及多 MIME 剪贴板。
  - 支持跨进程远程窗口表面 blit（`win32u/dce.c` 的 `WM_WINE_REMOTE_BLIT`）、沿 owner 链回退窗口图标（`win32u/{window,defwnd}.c`）、动态 tooltip 文本缓冲（`comctl32/tooltips.c`）以及 `xul.dll` `VirtualQuery` >32 MB 栈限制补丁（`mshtml/nsembed.c`）。
- **Windows 10 / GNOME 双风格 UI 主题引擎（浅色 / 深色模式）**：
  - 共享主题引擎（`include/wine/modern_ui.h`），可在 **Windows 10 经典**（`win10`）与 **Linux GNOME / Adwaita**（`gnome`）风格以及 **浅色 / 深色模式**（`WINE_UI_STYLE`、`WINE_DARK_MODE` 或 `AppsUseLightTheme`）之间切换。
  - 完整深色栈：`dwmapi` 支持 `DWMWA_USE_IMMERSIVE_DARK_MODE`（`19`/`20`）、`uxtheme` 支持 `DarkMode_Explorer` / `__DarkMode` 别名类及深色序数（`133`/`135`/`136`/`137`）、`win32u/{defwnd,menu}.c` 深色非客户区边框/标题栏/菜单、`uxtheme/scrollbar.c` 与 `user32/scroll.c` 深色滚动条，以及覆盖 `user32`、`comctl32`、`comctl32_v6`、`credui`、`shell32`、`wineboot`、`winecfg`（含 `po/zh_CN.po` 汉化）与 `notepad.exe`（含 HiDPI 字体缩放）的深色适配。
  - `winecfg` 内置显示后端（`Wayland` / `Auto` / `X11`）、UI 风格、颜色模式实时切换（广播 `ImmersiveColorSet` 与 `WM_THEMECHANGED`）及 Direct2D 抗锯齿模式配置。
- **字体排版、Direct2D/DXGI 与科研矢量渲染**：
  - `dlls/dwrite` 1/4 像素亚像素字形定位缓存与光栅化，`dlls/win32u/freetype.c` 支持 `FT_Outline_EmboldenXY` 笔画加粗并绕过旧版 `GASP_DOGRAY` 降级限制，`dlls/win32u/font.c` 抑制 CR/LF 控制字符的 `.notdef` 豆腐块。
  - `dlls/d2d1` 修复 HiDPI 裁剪/单位、补齐 SVG 根元素、命令列表/特效回放（含自定义特效顶点着色器与常量缓冲）、着色器解析与 4× MSAA 抗锯齿；`dlls/dxgi` 在 Flip 交换链后保留后缓冲拷贝。
  - `dlls/fontsub` 实现 HarfBuzz 字体子集化以支持 EMF 转 PDF。
  - GDI+/EMF+ 根因修复：`dlls/gdiplus/graphics.c` 在 `GdipTransformPoints` 中正确包含 `gdi_transform`、`dlls/gdiplus/metafile.c` 补全 EMF+ `auto_frame` 包围框累积、`dlls/gdi32/emfdc.c` 尊重 `TA_UPDATECP` 文本包围框——无需原生 `GdiPlus.dll` 即可消除双重缩放与导出偏移。
- **纯净离线运行时策略（移除自动下载）**：
  - 删除 `dlls/appwiz.cpl/addons.c`，彻底清除 Gecko/Mono 下载地址、下载/校验/安装对话框及 `~/.cache/wine` MSI 隐式自动安装。
  - `control.exe appwiz.cpl install_gecko` / `install_mono` 输出警告并立即返回 `TRUE`，防止 `shell32/control.c` 回退打开添加/删除程序。
  - `mshtml` 保留显式本地 `GeckoPath` / datadir / unix 查找逻辑，`mscoree` 保留本地运行时查找逻辑。
- **Office 2024 Win32 / COM / WinRT / WMI / 网络与授权支持**：
  - `sppc/slc` 许可存储、`pkeyconfig-office.xrm-ms` 校验与 KMS v6 客户端（`SLSetAuthenticationData` 诚实返回 `SL_E_NOT_SUPPORTED`，不绕过微软授权）。
  - `efswrt` `ProtectionPolicyManager` WinRT stub、`wbemprox/wbemdisp/wscript`、`combase/oleaut32`、`kernel32/kernelbase/user32`、`wintrust/virtdisk/xmllite`、`windows.globalization/windows.web`、`wininet/winhttp` 以及 `msado15/shcore/shell32` 等兼容性修复。

完整模块清单与提交映射见 [CHANGES-OFFIX.md](CHANGES-OFFIX.md)。

## 预编译版本（独立安装）

面向 `x86_64` Linux 的 WoW64（`i386,x86_64`）精简可重定位预编译包通过 GitHub Actions 自动发布（基于 Ubuntu 24.04 构建，兼容 glibc >= 2.39 的现代发行版，如 Ubuntu 24.04+/26.04+、Debian 13+、Fedora 40+、Arch 等）：

- 下载地址：<https://github.com/Jinhao0113/offix-wine/releases/latest>

```bash
# 校验完整性
sha256sum -c SHA256SUMS.txt

# 解压到任意目录（完全可重定位）
mkdir -p ~/.local/opt
tar -xJf offix-wine-*-linux-x86_64.tar.xz -C ~/.local/opt

# 直接运行（或将 ~/.local/opt/offix-wine/bin 加入 PATH）
~/.local/opt/offix-wine/bin/wine --version
~/.local/opt/offix-wine/bin/winecfg
~/.local/opt/offix-wine/bin/wine app.exe
```

宿主系统需具备常见运行库：Wayland（`libwayland-client`、`libwayland-egl`、`libxkbcommon`、`libxkbregistry`）、X11（`libX11`、`libXext`）、GnuTLS、FreeType、Fontconfig、HarfBuzz subset（`libharfbuzz-subset0`）、Vulkan/OpenGL 与 PulseAudio/ALSA。

> 说明：由于已移除 Gecko/Mono 自动下载，如需在前缀中使用 MSHTML/Gecko，请显式配置 `HKLM\Software\Wine\MSHTML\<ver>\GeckoPath`（或放置于受支持的本地目录）。

## 从源码构建（WoW64）

目标平台：`x86_64` Linux（已在 **Ubuntu 26.04 LTS** 实测）。若在 [Offix](https://github.com/Jinhao0113/offix) 主仓库中构建，建议直接运行 `./scripts/build-wine.sh`（自动完成依赖校验、`libxkbregistry-dev` 本地 sysroot 回退与 PE 导出/资源校验）。

### 主要构建依赖（Ubuntu / Debian）

```bash
sudo apt-get install --no-install-recommends \
  build-essential gcc-mingw-w64-x86-64-posix gcc-mingw-w64-i686-posix \
  bison flex autoconf pkg-config gettext perl git \
  libgnutls28-dev libfreetype-dev libfontconfig-dev \
  libwayland-dev wayland-protocols libxkbcommon-dev libxkbregistry-dev \
  libx11-dev libxext-dev libxrender-dev libxrandr-dev libxcursor-dev \
  libxi-dev libxcomposite-dev libxfixes-dev libxinerama-dev libxxf86vm-dev \
  libvulkan-dev libgl-dev libegl-dev libharfbuzz-dev \
  libpulse-dev libasound2-dev libcups2-dev libdbus-1-dev libudev-dev
```

### 独立目录构建

```bash
mkdir -p ../offix-wine-build && cd ../offix-wine-build
../wine/configure --prefix="$HOME/.local/share/office-for-linux/wine" --enable-archs=i386,x86_64
make -j"$(nproc)"
make install
```

> 说明：由于已移除 Gecko/Mono 自动下载，如需在前缀中使用 MSHTML/Gecko，请显式配置 `HKLM\Software\Wine\MSHTML\<ver>\GeckoPath`（或放置于受支持的本地目录）。

## 运行时配置项

| 环境变量 / 注册表键 | 取值与用途 |
|---|---|
| `WINE_UI_STYLE` / `HKCU\Software\Wine\UI\Style` | `win10`（默认，Windows 10 经典）或 `gnome`（Linux GNOME / Adwaita） |
| `WINE_DARK_MODE` / `HKCU\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize\AppsUseLightTheme` | 颜色模式：`1`/`true`/`dark`（`AppsUseLightTheme=0`）为深色，`0`/`false`/`light`（`AppsUseLightTheme=1`）为浅色；支持在 `winecfg` 中实时切换 |
| `WINE_D2D_AA_MODE` / `HKCU\Software\Wine\Direct2D\AntialiasMode` | `shader`（默认）、`msaa`（4× MSAA）、`both` 或 `off`（也支持 `AppDefaults\<exe>\Direct2D`） |
| `HKCU\Software\Wine\Drivers\Graphics` | 图形驱动顺序（`wayland`、`wayland,x11` 或 `x11`；默认 `mac,wayland,x11`） |
| `HKCU\Software\Wine\Drivers\DisplayBackend` | `winecfg` 持久化的显示后端偏好（`wayland`、`auto` 或 `x11`） |
| `OFFICE_UNDECORATED=1` | 裁剪 Office 窗口外围边框条（`dwmapi`） |
| `HKLM\Software\Wine\MSHTML\<ver>\GeckoPath` | 显式本地 Wine Gecko 路径（无自动下载回退） |

## 维护与上游变基

- 上游仓库：`https://github.com/wine-mirror/wine.git`（基准标签：`wine-12.0-rc3`）
- 分支仓库：`https://github.com/Jinhao0113/offix-wine.git`（分支：`office-2024`）
- 查看相对上游提交：`git log --oneline wine-12.0-rc3..HEAD`

## 上游 Wine、问题反馈与许可证

`offix-wine` 衍生自 **Wine**（<https://www.winehq.org/>），遵循 GNU LGPL-2.1-or-later 协议（见 [../LICENSE](../LICENSE) 与 [../COPYING.LIB](../COPYING.LIB)）。

- **请勿将 `offix-wine` 特有问题直接提交至上游 Wine Bugzilla**（除非已在未修改的上游 Wine 上复现）；分支问题请反馈至 <https://github.com/Jinhao0113/offix>。
- 上游资源：[WineHQ](https://www.winehq.org/)、[Wine Wiki](https://gitlab.winehq.org/wine/wine/-/wikis/)、[Wine GitLab](https://gitlab.winehq.org/wine/wine)、[Bugzilla](https://bugs.winehq.org/)。
- 上游作者与维护者信息保留在 [../AUTHORS](../AUTHORS) 与 [../MAINTAINERS](../MAINTAINERS)。
