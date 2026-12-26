# offix-wine

**`offix-wine`** (branch `office-2024`, based on upstream Wine `wine-12.0-rc3`) is a self-maintained WoW64 Wine fork powering [Offix](https://github.com/Jinhao0113/offix) — running **Microsoft Office Home 2024 (Word, Excel, PowerPoint)** and broader Win32 desktop / scientific workloads (including verified **OriginPro 2027** `page.aa=1` anti-aliased GDI+/EMF+ rendering) cleanly on modern Linux desktops.

All changes live directly as git commits on top of `wine-12.0-rc3` (no external patch queue, no binary byte-patches, no forwarding shims).

- Chinese README: [documentation/README-zh_cn.md](documentation/README-zh_cn.md)
- Detailed technical changelog: [documentation/CHANGES-OFFIX.md](documentation/CHANGES-OFFIX.md)
- License: GNU LGPL-2.1-or-later ([LICENSE](LICENSE), [COPYING.LIB](COPYING.LIB))

## Key Changes Over Upstream Wine 12.0-rc3

- **Native Wayland display (`winewayland.drv`)**:
  - Default driver order changed to `mac,wayland,x11` (`programs/explorer/desktop.c`).
  - Win32 child `client_surface` and popup `wl_subsurface` Z-order restacking (fixing Excel grids, Ribbon dropdowns, and layered child clipping/stacking alongside `server/window.c`), pointer cursor restoration on pointer enter/leave, owned modal `xdg_toplevel_set_parent`, borderless Office framing (`dwmapi`), and maximize/restore geometry sync.
  - Per-app desktop `app_id` mapping, `zxdg_exporter_v2` transient parent handles for native `xdg-desktop-portal` file dialogs (`comdlg32/host_dialog.c`), `xdg_activation_v1` focus handoff, fractional/integer HiDPI (`wp_fractional_scale_v1` + `wp_viewporter`), `zwp_text_input_v3` IME + `msctf` TSF caret tracking, headless/DPMS output fallback, and multi-MIME clipboard support.
  - Cross-process remote window surface blit (`WM_WINE_REMOTE_BLIT` in `win32u/dce.c`), owner-chain icon lookup (`win32u/{window,defwnd}.c`), dynamic tooltip text buffers (`comctl32/tooltips.c`), and `xul.dll` `VirtualQuery` >32 MB stack clamp (`mshtml/nsembed.c`).
- **Dual Desktop UI Theme Engine (Light & Dark Modes)**:
  - Shared theme engine (`include/wine/modern_ui.h`) with switchable **Windows 10 Classic** (`win10`) and **Linux GNOME / Adwaita** (`gnome`) styles in both **Light** and **Dark** color modes (`WINE_UI_STYLE`, `WINE_DARK_MODE`, or `AppsUseLightTheme`).
  - Full dark-mode stack: `DWMWA_USE_IMMERSIVE_DARK_MODE` (`19`/`20` in `dwmapi`), UxTheme `DarkMode_Explorer` / `__DarkMode` alias classes and dark ordinals (`133`/`135`/`136`/`137`), dark non-client frames/titlebars/menus (`win32u/{defwnd,menu}.c`), dark scrollbars (`uxtheme/scrollbar.c`, `user32/scroll.c`), and dark controls across `user32`, `comctl32`, `comctl32_v6`, `credui`, `shell32`, `wineboot`, `winecfg` (plus `po/zh_CN.po` translations), and `notepad.exe` (with HiDPI font scaling).
  - Persistent display backend selector (`Wayland` / `Auto` / `X11`), UI style switcher, live Light/Dark Color mode toggle (broadcasting `ImmersiveColorSet` and `WM_THEMECHANGED`), and Direct2D antialiasing controls inside `winecfg`.
- **Typography, Direct2D/DXGI & Scientific Vector Rendering**:
  - DirectWrite quarter-pixel subpixel glyph origin caching/rasterization (`dlls/dwrite`), FreeType `FT_Outline_EmboldenXY` stem darkening + legacy `GASP_DOGRAY` bypass (`dlls/win32u/freetype.c`), and CR/LF control-character `.notdef` glyph suppression (`dlls/win32u/font.c`).
  - Direct2D HiDPI clip/units fixes, SVG root element, command-list/effect playback with custom vertex shaders & constant buffers, configurable shader / 4× MSAA antialiasing (`dlls/d2d1`), and flip-swapchain backbuffer copy preservation (`dlls/dxgi`).
  - HarfBuzz font subsetting (`dlls/fontsub`) for EMF-to-PDF export.
  - Root-cause GDI+/EMF+ fixes: `GdipTransformPoints` device-space `gdi_transform` mapping (`dlls/gdiplus/graphics.c`), EMF+ `auto_frame` bounds accumulation (`dlls/gdiplus/metafile.c`), and `TA_UPDATECP` text bounds (`dlls/gdi32/emfdc.c`) — eliminating double-scaling and clipped/shifted exports without native `GdiPlus.dll`.
- **Offline-Clean Addon Policy (No Auto-Download)**:
  - Removed `dlls/appwiz.cpl/addons.c`, all Gecko/Mono download URLs, download/SHA/install dialogs, and implicit `~/.cache/wine` MSI auto-installation.
  - `control.exe appwiz.cpl install_gecko` / `install_mono` log a warning and return `TRUE` immediately so `shell32/control.c` does not open Add/Remove Programs.
  - `mshtml` retains explicit local `GeckoPath` / datadir / unix lookup helpers, and `mscoree` retains local runtime lookup helpers.
- **Office 2024 Win32, COM, WinRT, WMI, Networking & Licensing**:
  - `sppc/slc` license store, `pkeyconfig-office.xrm-ms` validation, KMS v6 client, and honest `SL_E_NOT_SUPPORTED` for `SLSetAuthenticationData` (never bypasses Microsoft licensing).
  - `efswrt` `ProtectionPolicyManager` WinRT stub, `wbemprox/wbemdisp/wscript` `SoftwareLicensing*` WMI + `IServiceProvider`, `combase/oleaut32` fixes, `kernel32/kernelbase/user32` Office 2024 APIs & WebView2 159 guards, `wintrust/virtdisk/xmllite`, `windows.globalization/windows.web`, `wininet/winhttp`, and `msado15/shcore/shell32` improvements.

See [documentation/CHANGES-OFFIX.md](documentation/CHANGES-OFFIX.md) for the full subsystem breakdown and commit map.

## Prebuilt Releases (Standalone Install)

Prebuilt, stripped, relocatable WoW64 (`i386,x86_64`) builds for `x86_64` Linux (built on Ubuntu 24.04, compatible with glibc >= 2.39 such as Ubuntu 24.04+/26.04+, Debian 13+, Fedora 40+, and Arch) are published via GitHub Actions:

- Download: <https://github.com/Jinhao0113/offix-wine/releases/latest>

```bash
# Verify integrity
sha256sum -c SHA256SUMS.txt

# Extract anywhere (fully relocatable)
mkdir -p ~/.local/opt
tar -xJf offix-wine-*-linux-x86_64.tar.xz -C ~/.local/opt

# Run directly (or add ~/.local/opt/offix-wine/bin to PATH)
~/.local/opt/offix-wine/bin/wine --version
~/.local/opt/offix-wine/bin/winecfg
~/.local/opt/offix-wine/bin/wine app.exe
```

Runtime libraries expected on the host system: Wayland (`libwayland-client`, `libwayland-egl`, `libxkbcommon`, `libxkbregistry`), X11 (`libX11`, `libXext`), GnuTLS, FreeType, Fontconfig, HarfBuzz subset (`libharfbuzz-subset0`), Vulkan/OpenGL, and PulseAudio/ALSA.

> Note: Because automatic Gecko/Mono downloading is removed, prefixes requiring MSHTML/Gecko must explicitly configure `HKLM\Software\Wine\MSHTML\<ver>\GeckoPath` (or place Gecko in a supported local directory).

## Building from Source (WoW64)

Target platform: `x86_64` Linux (tested on **Ubuntu 26.04 LTS**). If building inside the [Offix](https://github.com/Jinhao0113/offix) superproject, prefer running `./scripts/build-wine.sh` from the repository root, which handles configure checks, `libxkbregistry-dev` sysroot fallback, and PE export/resource verification automatically.

### Key Build Dependencies (Ubuntu / Debian)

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

### Standalone Out-of-Tree Build

```bash
mkdir -p ../offix-wine-build && cd ../offix-wine-build
../wine/configure --prefix="$HOME/.local/share/office-for-linux/wine" --enable-archs=i386,x86_64
make -j"$(nproc)"
make install
```

> Note: Because automatic Gecko/Mono downloading is removed, prefixes requiring MSHTML/Gecko must explicitly configure `HKLM\Software\Wine\MSHTML\<ver>\GeckoPath` (or place Gecko in a supported local directory).

## Runtime Configuration Knobs

| Environment Variable / Registry Key | Values / Purpose |
|---|---|
| `WINE_UI_STYLE` / `HKCU\Software\Wine\UI\Style` | `win10` (default, Windows 10 Classic) or `gnome` (Linux GNOME / Adwaita) |
| `WINE_DARK_MODE` / `HKCU\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize\AppsUseLightTheme` | Color mode: `1`/`true`/`dark` (`AppsUseLightTheme=0`) for Dark Mode or `0`/`false`/`light` (`AppsUseLightTheme=1`) for Light Mode; live-toggleable in `winecfg` |
| `WINE_D2D_AA_MODE` / `HKCU\Software\Wine\Direct2D\AntialiasMode` | `shader` (default), `msaa` (4× MSAA), `both`, or `off` (also supports `AppDefaults\<exe>\Direct2D`) |
| `HKCU\Software\Wine\Drivers\Graphics` | Graphics driver order (`wayland`, `wayland,x11`, or `x11`; default `mac,wayland,x11`) |
| `HKCU\Software\Wine\Drivers\DisplayBackend` | Persistent `winecfg` backend preference (`wayland`, `auto`, or `x11`) |
| `OFFICE_UNDECORATED=1` | Strip outer Office window frame border strip (`dwmapi`) |
| `HKLM\Software\Wine\MSHTML\<ver>\GeckoPath` | Explicit local path to Wine Gecko directory (no auto-download fallback) |

## Maintaining & Rebasing

- Upstream remote: `https://github.com/wine-mirror/wine.git` (base tag: `wine-12.0-rc3`)
- Fork remote: `https://github.com/Jinhao0113/offix-wine.git` (branch: `office-2024`)
- Inspect fork commits: `git log --oneline wine-12.0-rc3..HEAD`

## Upstream Wine, Bug Reporting & License

`offix-wine` is derived from **Wine** (<https://www.winehq.org/>), released under the GNU Lesser General Public License v2.1 or later (see [LICENSE](LICENSE) and [COPYING.LIB](COPYING.LIB)).

- **Do not report `offix-wine`-specific bugs to upstream Wine Bugzilla** unless you have reproduced them on unmodified upstream Wine. Report fork issues in <https://github.com/Jinhao0113/offix>.
- Upstream resources: [WineHQ](https://www.winehq.org/), [Wine Wiki](https://gitlab.winehq.org/wine/wine/-/wikis/), [Wine GitLab](https://gitlab.winehq.org/wine/wine), [Bugzilla](https://bugs.winehq.org/).
- Upstream author and maintainer lists are preserved in [AUTHORS](AUTHORS) and [MAINTAINERS](MAINTAINERS).
