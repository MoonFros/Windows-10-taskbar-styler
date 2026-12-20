# Windows 10 Taskbar Styler (Windhawk Mod)

An ultra-modern taskbar styler mod for **Windows 10 (2004+ / 22H2)** built for [Windhawk](https://windhawk.net/).

> **Note:** The Windows 10 taskbar is Win32-based (not XAML like Windows 11). This mod uses `SetWindowCompositionAttribute`, window regions, and a layered overlay window. It guards against Windows 11 (build 22000+) and exits cleanly without touching the XAML taskbar.

## Files

- `win10-taskbar-styler.wh.cpp` — Complete single-file Windhawk mod (`v1.2.0`).

## Features (v1.2.0)

- **Appearance modes:** `Normal`, `Clear`, `Blur`, `Acrylic`, `Opaque`
- **Tint color & opacity:** `#RRGGBB` or `#AARRGGBB` (hex alpha overrides the opacity slider)
- **Dynamic states:** Separate styles for maximized window (per monitor), Start menu open, and Search / Task View open (process-name based, language independent)
- **Smooth transitions:** Optional color/opacity fade (`~150 ms` configurable) via a lightweight `SetTimer` on the taskbar thread
- **Per-app rules:** Comma-separated process list (e.g. `chrome.exe,code.exe`) to override style when foreground or maximized
- **Theme & schedule:** Optional Windows light/dark theme tint and day/night hour schedule
- **Windows accent color:** Optional tint from `HKCU\Software\Microsoft\Windows\DWM\ColorizationColor` with brightness & saturation offsets
- **Presets:** `Custom`, `Glass`, `Dark Dock`, `Minimal Clear`, `Accent`
- **Floating pill & rounded corners:** Visual-only inset via `SetWindowRgn` (never moves or resizes the real taskbar window)
- **Anti-aliased border & shadow/glow:** Layered overlay window with solid or two-color gradient ring (angle setting) and optional soft drop shadow/glow
- **Safe taskbar tweaks:** Optional hide for the "Show desktop" sliver (`TrayShowDesktopButtonWClass`)
- **Auto-contrast:** Optional tint luminance nudge on Clear/Blur using the system theme
- **Diagnostics:** Configurable log level (`0` Off, `1` Errors/lifecycle, `2` Verbose state reasons)
- **Multi-monitor & live reload:** `CreateWindowExW` hook catches newly created `Shell_*TrayWnd` windows; full cleanup runs on the taskbar's own thread

## Honest Limitations

- **Centering task buttons** is intentionally not included: on Windows 10 it requires fragile hooks into internal `MSTaskListWClass` / `ReBarWindow32` layout logic.
- **Auto-contrast** uses the Windows light/dark theme as a fast, zero-disk luminance hint rather than decoding wallpaper image files inside `explorer.exe`.
- **Acrylic lag on older builds:** Windows 10 1903/1909 may lag when dragging windows over an Acrylic taskbar (`Blur` or `Clear` is smoother).
- **Normal mode / disabling:** Sends `WM_THEMECHANGED` after disabling the accent; if the taskbar stays tinted on a particular build, restarting Explorer resets it.

## How to Add It to Windhawk

1. Open **Windhawk** and click **Create a new mod** (or edit your existing mod).
2. Replace the code with the contents of `win10-taskbar-styler.wh.cpp`.
3. Click **Compile** (`Ctrl+B`), then **Enable mod**.
4. Configure options under the **Settings** tab.
