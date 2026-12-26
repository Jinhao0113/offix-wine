# offix-wine Technical Changelog

This document catalogs every subsystem modification carried on the `office-2024` branch of `offix-wine` relative to upstream tag `wine-12.0-rc3`.

## 1. Native Wayland Display & Desktop Integration
- **`dlls/winewayland.drv/`**, **`server/window.c`** (plus `xdg-activation-v1.xml`, `xdg-foreign-unstable-v2.xml`):
  - Win32 child `client_surface` and popup `wl_subsurface` Z-order restacking so Office Ribbon dropdowns, Excel grids, and layered child controls paint reliably on native Wayland.
  - Pointer cursor restoration on Wayland pointer enter/leave (`waylanddrv.h`, `wayland_pointer.c`) and layered child clipping/offset/stacking fixes (`server/window.c`, `wayland_surface.c`, `window.c`).
  - Owned modal `xdg_toplevel_set_parent` relationships, maximize/restore & normal-rect tracking (`normal_rect` / `has_normal_rect`), and shaped window handling.
  - Per-app desktop `app_id` mapping (`process_app_id`).
  - `zxdg_exporter_v2` transient parent handle export (`__wine_wayland_exported_handle`) and `xdg_activation_v1` focus handoff (`WAYLAND_ActivateWindow`).
  - Primary scale helper (`wayland_get_primary_scale`) and fractional HiDPI synchronization (`wp_fractional_scale_v1` + `wp_viewporter`).
  - `zwp_text_input_v3` IME HKL and `cursor_rectangle` tracking (`cursor_hwnd`, `cursor_rect`, `has_cursor_rect`).
  - Headless/DPMS output fallback and multi-MIME clipboard enhancements (`wayland_data_device.c`).
- **`dlls/win32u/{dce.c,message.c,spy.c,win32u_private.h,window.c}`**, **`include/ntuser.h`**:
  - Added cross-process remote window surface blit (`WM_WINE_REMOTE_BLIT` / `flush_remote_window_surface`) for drivers without `pPutImage`, and owner-chain window icon fallback (`window.c`, `defwnd.c`).
- **`dlls/comdlg32/host_dialog.c`**:
  - Prefer `wayland:<handle>` exported via `__wine_wayland_exported_handle` when parenting native `xdg-desktop-portal` FileChooser dialogs, falling back to `x11:<xid>`; widen `parent_win` buffer to 256 bytes.
- **`dlls/dwmapi/dwmapi_main.c`**:
  - Strip outer Office window frame border strip under `OFFICE_UNDECORATED=1` (`office_frame_wndproc_outer`), guarding monitor work-area clipping to frames extending above/left of `mi.rcWork`.
  - Implement `DWMWA_USE_IMMERSIVE_DARK_MODE` (attributes `19` and `20`) in `DwmSetWindowAttribute` / `DwmGetWindowAttribute` with `__WINE_DARK_MODE` window property and `ntdll` registry fallback (`RtlOpenCurrentUser` / `NtOpenKey` / `NtQueryValueKey`).
- **`dlls/msctf/`**:
  - Bridge TSF caret/selection updates (`OnSelectionChange` / `OnLayoutChange` / `OnTextChange`) into `NtUserCallTwoParam_SetIMECompositionRect` for both Wayland and X11 IME candidate window placement.
- **`dlls/win32u/input.c`**:
  - Switch `WM_PALETTEISCHANGING` broadcast in `set_active_window` to non-blocking `send_notify_message`.
- **`programs/explorer/desktop.c`**:
  - Update default graphics driver order from `mac,x11,wayland` to `mac,wayland,x11`.

## 2. Dual Desktop UI Theme Engine (Light & Dark Modes) & Settings
- **`include/wine/modern_ui.h`** (registered in `include/Makefile.in`):
  - Shared dual-theme engine supporting `MUI_STYLE_WIN10` (Windows 10 Classic) and `MUI_STYLE_GNOME` (Linux GNOME / Adwaita) in both Light and Dark color modes (`mui_tokens_for(gnome, dark)`), resolved via `WINE_UI_STYLE`, `WINE_DARK_MODE`, or `HKCU\Software\Wine\UI\Style` / `HKCU\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize\AppsUseLightTheme` with 250 ms cache, invalidation hooks, and `mui_is_window_dark(hwnd)` (`NtUserGetAncestor` under `_USER32_`).
- **`dlls/uxtheme/{draw.c,msstyles.c,msstyles.h,property.c,scrollbar.c,system.c}`**, **`dlls/win32u/{defwnd.c,menu.c,win32u_private.h}`**:
  - Added `is_dark` bitfield to `THEME_CLASS`, `DarkMode_` prefix stripping, and cached `__DarkMode` alias classes in `MSSTYLES_OpenThemeClass` so per-window dark mode never mutates shared light classes.
  - Implemented `AllowDarkModeForWindow (133)`, `SetPreferredAppMode (135)`, `FlushMenuThemes (136)`, and `IsDarkModeAllowedForWindow (137)`; updated `SetWindowTheme` and `open_theme_data`.
  - Updated procedural rendering (`UXTHEME_DrawModernProcedural`, adding `Status`), `GetThemeColor` (`TMT_TEXTCOLOR` / `TMT_FILLCOLOR`), and `UXTHEME_ScrollBarDraw` (per-window `DarkMode_Explorer::Scrollbar` for NC scrollbars and bypassing `get_55aa_brush()` / light system brushes for `SB_CTL` dark tracks).
  - Implemented `is_window_dark_mode()` and dark non-client frames, borders, captions, caption buttons, menu bars, and popup menus (leaving `MF_OWNERDRAW` untouched).
- **`dlls/user32/{button.c,combo.c,cursoricon.c,msgbox.c,scroll.c}`**:
  - Restyled buttons, checkboxes, radios, groupboxes, comboboxes, cursors/icons, message boxes, and non-themed scrollbars (`SCROLL_DrawDarkBar`) for Light and Dark modes.
- **`dlls/comctl32/{listview.c,progress.c,tooltips.c,trackbar.c,treeview.c}`**, **`dlls/comctl32_v6/{button.c,taskdialog.c}`**:
  - Added dark-mode rendering for listviews (`bCustomBk` tracking), treeviews, progress bars, trackbars, v6 buttons, and task dialogs; replaced fixed-size `INFOTIPSIZE` tooltip buffer with dynamic heap allocation (`tooltips.c`).
- **`dlls/credui/`**, **`dlls/shell32/{dialogs.c,shell32.rc,shell32_main.c,shlfileop.c}`**, **`programs/wineboot/`**:
  - Restyled credential dialogs, shell dialogs, file operation progress UI, and boot/shutdown dialogs.
- **`programs/winecfg/{main.c,theme.c,winecfg.rc,x11drvdlg.c}`**, **`po/zh_CN.po`**:
  - Added UI style switcher, live Light/Dark **Color mode** (`颜色模式(&M):`) toggle applying on Apply/OK with `WM_SETTINGCHANGE("ImmersiveColorSet")` and `WM_THEMECHANGED` broadcasts, persistent display backend selector (`Wayland` / `Auto` / `X11`), Direct2D antialiasing controls, dark-mode `WM_CTLCOLOREDIT` / `WM_CTLCOLORLISTBOX` handling, and updated Simplified Chinese translations.
- **`programs/notepad/{main.h,main.c}`**:
  - Fixed HiDPI font scaling (`iDpi`, DPI-scaled `Consolas` default, legacy `System` auto-heal, `WM_DPICHANGED`) and added Dark Mode support (`hEditBg`, `WM_CTLCOLOREDIT`, `WM_THEMECHANGED`, `WM_SETTINGCHANGE`).

## 3. Typography, Direct2D/DXGI & Scientific Vector Rendering
- **`dlls/dwrite/{dwrite_private.h,font.c,freetype.c,gdiinterop.c,unixlib.h}`**:
  - Quarter-pixel subpixel glyph origin splitting (`split_subpixel_origin`), cache key encoding (`glyph_bitmap_cache_mode`), and coverage blending (`blend_coverage`).
- **`dlls/win32u/{font.c,freetype.c}`**:
  - Suppress `.notdef` tofu boxes for CR/LF control characters in `get_glyph_outline` (`font.c`).
  - Bypass restrictive legacy `GASP_DOGRAY` table downgrades to 1-bit bitmaps when font smoothing is active (preserving smooth grayscale AA on SimSun, Times New Roman, and Symbol at 8–20 ppem).
  - Add `FT_Outline_EmboldenXY` stem darkening curve (`compute_stem_darkening`) for small ppem (`< 48`).
- **`dlls/d2d1/{d2d1_private.h,device.c,effect.c}`**:
  - HiDPI clip transform order, `D2D1_UNIT_MODE_PIXELS` scaling, SVG root element support, command list playback, custom effect vertex shader & constant buffer support (`custom_effect_vs`, `ps_cb_data`, `input_desc`), `ColorMatrix` opacity propagation, `GaussianBlur` glow approximation, geometry join/cubic Bezier accuracy, and configurable `shader` / `msaa` / `both` / `off` antialiasing.
- **`dlls/dxgi/`**:
  - Preserve distinct backbuffers on `FLIP_SEQUENTIAL` swapchains via `wined3d_device_context_copy_resource` after `Present` to prevent dirty-rect flicker.
- **`dlls/fontsub/`**:
  - HarfBuzz font subsetting for EMF-to-PDF export.
- **`dlls/gdi32/emfdc.c`**:
  - Respect `TA_UPDATECP` and `GetCurrentPositionEx` when computing `EMREXTTEXTOUTW` bounding rectangles (`rclBounds`).
- **`dlls/gdiplus/{gdiplus_private.h,graphics.c,metafile.c}`**:
  - Map `CoordinateSpaceDevice` <-> `WineCoordinateSpaceGdiDevice` in public `GdipTransformPoints` so `graphics->gdi_transform` is included consistently with native Windows GDI+ (while keeping internal callers in `graphics.c` and `metafile.c` on `gdip_transform_points` to avoid double-scaling).
  - Add `METAFILE_AdjustFrameRect` / `METAFILE_AdjustFramePath` helpers across EMF+ draw/fill recording paths so `auto_frame` metafiles populate accurate `ENHMETAHEADER.rclFrame` bounds.
  - Verified with Wine `gdiplus` conformance tests (`graphics`: 6066/0 failures, `metafile`: 1984/0 failures, `region`: 6042/0 failures) and OriginPro 2027 `page.aa=1` live rendering and PNG export without `@GAAA=0;` or native `GdiPlus.dll`.

## 4. Offline-Clean Runtime Addon Policy
- **`dlls/appwiz.cpl/`** (`addons.c` deleted; `Makefile.in`, `appwiz.c`, `appwiz.h`, `appwiz.rc`, `res.h` updated):
  - Removed all Gecko/Mono download URLs, download/SHA verification/install dialogs, `urlmon`/`bcrypt`/`msi` dependencies, and implicit `~/.cache/wine` MSI installation.
  - `start_params()` logs a warning and returns `TRUE` for `install_gecko` and `install_mono` so `shell32/control.c` exits cleanly instead of falling back to `CPL_DBLCLK`.
- **`dlls/mshtml/nsembed.c`**:
  - Deleted `install_wine_gecko()` and its call in `load_gecko()`. Kept `find_wine_gecko_reg()`, `find_wine_gecko_datadir()`, and `find_wine_gecko_unix()` so explicit local `GeckoPath` loading continues to work.
  - Added `patch_xul_virtual_query()` / `gecko_VirtualQuery()` IAT hook in `load_xul()` to clamp `VirtualQuery` stack regions to 32 MB for Gecko compatibility.
- **`dlls/mscoree/mscoree_main.c`**:
  - Deleted `invoke_appwiz()` and replaced both calls in `install_wine_mono()` with `FALSE`. Kept local `get_mono_path()` / `get_support_msi()` lookup.

## 5. Office 2024 Win32, COM, WinRT, WMI, Networking & Licensing
- **`sppc/slc`** (`70a5f194a10`): License store, `pkeyconfig-office.xrm-ms` validation, KMS v6 client, and honest `SL_E_NOT_SUPPORTED` for `SLSetAuthenticationData`.
- **`efswrt`** (`769fc78309b`, `7de042de304`): `Windows.Security.EnterpriseData.ProtectionPolicyManager` WinRT stub and regenerated `configure`.
- **`wbemprox/wbemdisp/wscript`** (`cfe8a8f7553`): `SoftwareLicensingProduct`/`Service` WMI classes, `DISPATCH_METHOD`, and `IServiceProvider`.
- **`combase/oleaut32`** (`4f44afd4095`, `9061fc55b0d`): `CoRegisterActivationFilter` returning `S_OK`, STA shutdown, cross-thread stub release, typelib vft scaling, and out-of-proc `Invoke` leak fix.
- **`kernel32/kernelbase/user32`** (`b3fceee9fbd`, `b68c348bd68`): `SetFileShortNameW/A`, `FindPackagesByPackageFamily`, `QueueUserAPC2` guard, `COREWEBVIEW2_FORCED_HOSTING_MODE` ignore, `common.ver` version resource (preserving `WINE_REGISTRY`), and native `CalculatePopupWindowPosition` / `InheritWindowMonitor`.
- **`wintrust/virtdisk/xmllite`** (`3527b9000d0`): `SoftpubCleanup` handle fix, `ERROR_VIRTDISK_NOT_VIRTUAL_DISK`, and `IXmlWriter` `xmlns` deduplication.
- **`windows.globalization/windows.web`** (`d6ca0fd308d`, `cfc790591f2`): `ILanguageStatics`, JSON serialization, and `HttpBaseProtocolFilter` stub.
- **`wininet/winhttp`** (`8124a14c8b1`, `6ad1be8d7ad`): OneAuth tuning options, in-flight socket I/O cancellation on handle close, and `receive_timeout` fallback.
- **`msado15/shcore/shell32`** (`cfc790591f2`): `ADODB.Stream` encodings, memstream `Commit`, and `BindData2` fallback.

## Commit Map (`wine-12.0-rc3..HEAD`)

| Commit | Area |
|---|---|
| `70a5f194a10` | `sppc/slc`: license store, pkeyconfig validation, KMS v6 client |
| `769fc78309b` | `efswrt`: `ProtectionPolicyManager` WinRT stub |
| `cfe8a8f7553` | `wbemprox/wbemdisp/wscript`: `SoftwareLicensing` WMI & `IServiceProvider` |
| `4f44afd4095` | `combase`: `CoRegisterActivationFilter` returns `S_OK` |
| `3527b9000d0` | `wintrust/virtdisk/xmllite`: handle cleanup, non-VHD error, `xmlns` dedup |
| `b3fceee9fbd` | `kernel32/kernelbase/user32`: Office 2024 APIs, WebView2 guards, version info |
| `d6ca0fd308d` | `windows.globalization/windows.web`: `ILanguageStatics` & JSON serialization |
| `8124a14c8b1` | `wininet/winhttp`: accept OneAuth tuning options |
| `ca12888dbf4` | `d2d1/dxgi`: HiDPI clip/units, SVG/effect/AA pipeline, flip swapchain copy |
| `f475bc42114` | `msctf/dwmapi`: TSF IME spot bridge & Office border stripping |
| `2b538476bda` | `comdlg32/explorer/winecfg`: native Portal file dialogs & `zh_CN` strings |
| `7de042de304` | `build`: regenerate `configure` for `efswrt` |
| `b68c348bd68` | `kernelbase`: use `common.ver` for Wine 12.0-rc3 version resource |
| `9061fc55b0d` | `combase/oleaut32`: STA shutdown, stub release, typelib scaling, Invoke leak |
| `75449c4f315` | `fontsub/gdi32/gdiplus`: HarfBuzz font subsetting & EMF-to-PDF rendering |
| `cfc790591f2` | `msado15/shcore/shell32/windows.web`: `ADODB.Stream`, memstream, `BindData2`, `HttpBaseProtocolFilter` |
| `6ad1be8d7ad` | `winhttp/wininet`: cancel in-flight socket I/O & `receive_timeout` fallback |
| `a8d6b4edbf8` | `winewayland.drv`: surface stacking, portal export, IME, borderless windows |
| `f4a4d4aadd4` | `dwrite/win32u/d2d1`: subpixel glyphs, stem darkening, custom D2D1 effect shaders |
| `d318a0af06a` | `uxtheme/user32/comctl32/winecfg`: dual Win10/GNOME UI theme engine & backend settings |
| `dd74fb04eba` | `gdi32/gdiplus`: `GdipTransformPoints`, EMF+ `auto_frame` bounds, `TA_UPDATECP` |
| `70a2f61cb60` | `appwiz.cpl/mshtml/mscoree`: remove automatic Gecko/Mono download & implicit MSI installs |
| `ff4dbb5f8f5` | `docs`: rewrite README, zh_CN README, and add Offix Wine technical changelog |
| `50b61b68e03` | `winewayland.drv/server`: fix pointer cursor loss and layered child clipping/stacking |
| `52782b958cb` | `win32u/mshtml/comctl32`: remote window surface blit, owner icons, CR/LF glyph fix, dynamic tooltips, Gecko stack clamp |
| `a8ac34a2130` | `uxtheme/win32u/dwmapi/winecfg/notepad`: full Light/Dark mode support and Notepad HiDPI font scaling |

## Rebasing Guidelines
When rebasing onto a newer upstream Wine release:
1. Keep `upstream` pointing to `https://github.com/wine-mirror/wine.git` and fetch tags.
2. Rebase `office-2024` onto the target tag (`git rebase --onto <tag> wine-12.0-rc3 office-2024`).
3. Re-run `autoreconf` / `./configure` if `configure.ac` or `include/Makefile.in` changed.
4. Rebuild via `../scripts/build-wine.sh` and re-run `office2024 doctor`, `gdiplus` tests (`graphics`, `metafile`, `region`), and `research/check-wayland-office.py`.
