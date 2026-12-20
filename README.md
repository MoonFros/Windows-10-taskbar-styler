# Windows 10 Taskbar Styler (Windhawk Mod)

An ultra-modern taskbar styler mod for **Windows 10 (1903+ and 22H2)** built for [Windhawk](https://windhawk.net/).

> **Note:** The Windows 10 taskbar is Win32-based (not XAML like Windows 11). This mod uses `SetWindowCompositionAttribute` (the same approach as TranslucentTB) on `Shell_TrayWnd` and `Shell_SecondaryTrayWnd` windows, along with Win32 window regions and positioning APIs.

## Files

- `win10-taskbar-styler.wh.cpp` — Complete single-file Windhawk mod ready to compile and enable.

## Features

- **Appearance modes:** `Normal`, `Clear` (fully transparent), `Blur`, `Acrylic`, `Opaque`
- **Tint color & opacity:** Hex RGB/ARGB string (`#1E1E2E` or `#CC1E1E2E`) and `0–255` opacity
- **Dynamic states:** Separate mode, color, and opacity for:
  - Default (desktop / normal window)
  - Window maximized on that monitor
  - Start menu open
  - Task View / Search open
- **Multi-monitor:** Styles `Shell_TrayWnd` and every `Shell_SecondaryTrayWnd`; handles display changes and Explorer restarts (`TaskbarCreated`)
- **Modern look options:**
  - Rounded corners via `SetWindowRgn` (updates on resize)
  - Floating taskbar margins (horizontal & edge offsets)
  - Optional thin border line with custom color and thickness
  - Option to hide the taskbar background only while keeping icons visible
- **Live updates:** Changes apply immediately via `Wh_ModSettingsChanged` without restarting Explorer

## How to Add It to Windhawk

### Option A: Local (fastest, for testing)
1. Open **Windhawk** and click **Create a new mod**.
2. Replace all template code with the contents of `win10-taskbar-styler.wh.cpp`.
3. Click **Compile** (`Ctrl+B`).
4. Click **Enable mod**.
5. Customize options under the **Settings** tab.

### Option B: Publish to the official Windhawk catalog
1. Fork [`ramensoftware/windhawk-mods`](https://github.com/ramensoftware/windhawk-mods).
2. Add `win10-taskbar-styler.wh.cpp` as `mods/win10-taskbar-styler.wh.cpp`.
3. Commit and open a Pull Request.
4. Once merged, it appears in Windhawk's **Explore** tab.

### Option C: Share from this repository
Anyone can open the raw `win10-taskbar-styler.wh.cpp` file, copy it, and paste it into a new local mod in Windhawk (Option A).

## Known Limitations (Windows 10)

- **Acrylic lag on older builds:** Windows 10 1903/1909 can show compositor lag when dragging windows over an Acrylic taskbar; `Blur` or `Clear` is smoother.
- **Rounded corners clipping:** `SetWindowRgn` produces non-antialiased edges on Win32 windows; `6–12` px radii look cleanest.
- **Floating margins & maximized windows:** Standard appbar work areas are not resized, so maximized windows may sit close to floating margins.
- **Start / Search detection:** Relies on `Windows.UI.Core.CoreWindow` class/title heuristics, which can vary slightly across Windows 10 feature updates.
- **Border line:** Drawn during repaint; heavy Explorer redraws may briefly flicker it.

## How to Test Each Feature

1. **Modes & tint:** In Settings, switch `Default appearance mode` between `clear`, `blur`, `acrylic`, `opaque`, and `normal`; adjust `tintColor` and `opacity`.
2. **Dynamic states:**
   - Maximize a window on the primary (and secondary) monitor to verify `maximizedState`.
   - Open the Start menu to verify `startMenuState`.
   - Open Search or Task View (`Win+Tab`) to verify `taskViewSearchState`.
3. **Rounded corners:** Set `appearance.cornerRadius` to `10` and verify corners clip cleanly and update when resizing the taskbar.
4. **Floating taskbar:** Enable `appearance.enableFloating` and adjust `marginHorizontal` / `marginBottom`.
5. **Border line:** Enable `appearance.enableBorder`, set `borderColor` and `borderThickness`.
6. **Hide background only:** Toggle `appearance.hideBackgroundOnly` and confirm icons remain visible over the wallpaper.
7. **Cleanup:** Disable the mod in Windhawk and verify the taskbar returns to its original position, size, and appearance.
