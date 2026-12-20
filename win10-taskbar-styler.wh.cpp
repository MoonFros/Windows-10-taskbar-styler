// ==WindhawkMod==
// @id              win10-taskbar-styler
// @name            Windows 10 Taskbar Styler
// @description     Ultra-modern taskbar styling for Windows 10 (transparency, blur, acrylic, tint, dynamic states, rounded corners, floating margins, and border accent).
// @version         1.0.0
// @author          moonfros
// @github          https://github.com/moonfros
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -ldwmapi -luser32 -lgdi32 -lcomctl32
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Windows 10 Taskbar Styler

Style the Windows 10 taskbar (`Shell_TrayWnd` and `Shell_SecondaryTrayWnd`) with a modern,
TranslucentTB-inspired look plus optional rounded corners, floating margins, and a subtle
border line.

> **Note:** Because the Windows 10 taskbar is Win32-based (not XAML like Windows 11), this
> mod uses `SetWindowCompositionAttribute` and standard Win32 window styling APIs. A full
> XAML-style redesign is not possible on Windows 10.

## Features

- **Appearance modes:** `Normal`, `Clear` (fully transparent), `Blur`, `Acrylic`, `Opaque`
- **Custom tint color & opacity:** Hex ARGB color string (`#AARRGGBB` or `#RRGGBB`) and `0–255` opacity slider
- **Dynamic states:** Separate appearance, color, and opacity for:
  - Default (desktop / normal window)
  - Window maximized on that monitor
  - Start menu open
  - Task View / Search open
- **Multi-monitor support:** Styles the primary taskbar (`Shell_TrayWnd`) and all secondary
  taskbars (`Shell_SecondaryTrayWnd`), automatically reacting to display changes and Explorer restarts
- **Modern layout options:**
  - Rounded corners via `SetWindowRgn` (updates automatically on resize)
  - Floating taskbar with horizontal & bottom screen-edge margins
  - Optional thin border line with custom color and thickness
  - Option to hide only the taskbar background while keeping icons visible
- **Live reload:** Settings apply immediately without restarting Explorer

## Screenshots

_Add screenshots of your customized taskbar here after testing._

## Known Limitations (Windows 10)

- **Acrylic lag on older builds:** On some Windows 10 builds (1903/1909), dragging windows over
  an Acrylic taskbar can show slight compositor lag; `Blur` or `Clear` is smoother.
- **Rounded corners clipping:** `SetWindowRgn` produces non-antialiased edges on Win32 windows.
  Smaller radii (e.g., `6–12` px) tend to look cleanest.
- **Floating margins & maximized windows:** Windows does not automatically reserve the floating
  margin space for maximized windows without modifying appbars; keep margins subtle (`4–12` px).
- **Start / Search detection:** Uses window class/title heuristics (`Windows.UI.Core.CoreWindow`
  and `Shell_TrayWnd` state) which may vary slightly across Windows 10 feature updates.
- **Border line:** Drawn over the taskbar's non-client/client top edge during repaint; heavy
  Explorer redraws may momentarily flicker it.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- defaultState:
  - mode: acrylic
    $name: Default appearance mode
    $description: Taskbar style when no dynamic state is active.
    $options:
    - normal: Normal (Windows default)
    - clear: Clear (fully transparent)
    - blur: Blur
    - acrylic: Acrylic
    - opaque: Opaque
  - tintColor: "#1E1E2E"
    $name: Default tint color (hex RGB or ARGB)
    $description: Hex color such as #1E1E2E or #CC1E1E2E.
  - opacity: 140
    $name: Default tint opacity (0-255)
    $description: Alpha intensity applied to the tint color (0 = fully transparent, 255 = solid).
  $name: Default state

- maximizedState:
  - enabled: true
    $name: Enable maximized-window state
    $description: Switch taskbar style when a window is maximized on that monitor.
  - mode: opaque
    $name: Maximized appearance mode
    $options:
    - normal: Normal (Windows default)
    - clear: Clear (fully transparent)
    - blur: Blur
    - acrylic: Acrylic
    - opaque: Opaque
  - tintColor: "#14141F"
    $name: Maximized tint color (hex RGB or ARGB)
  - opacity: 235
    $name: Maximized tint opacity (0-255)
  $name: Maximized window state

- startMenuState:
  - enabled: true
    $name: Enable Start menu open state
    $description: Switch taskbar style when the Start menu is open.
  - mode: acrylic
    $name: Start menu appearance mode
    $options:
    - normal: Normal (Windows default)
    - clear: Clear (fully transparent)
    - blur: Blur
    - acrylic: Acrylic
    - opaque: Opaque
  - tintColor: "#202030"
    $name: Start menu tint color (hex RGB or ARGB)
  - opacity: 190
    $name: Start menu tint opacity (0-255)
  $name: Start menu state

- taskViewSearchState:
  - enabled: true
    $name: Enable Task View / Search state
    $description: Switch taskbar style when Task View or Windows Search is open.
  - mode: blur
    $name: Task View / Search appearance mode
    $options:
    - normal: Normal (Windows default)
    - clear: Clear (fully transparent)
    - blur: Blur
    - acrylic: Acrylic
    - opaque: Opaque
  - tintColor: "#1A1A28"
    $name: Task View / Search tint color (hex RGB or ARGB)
  - opacity: 175
    $name: Task View / Search tint opacity (0-255)
  $name: Task View / Search state

- appearance:
  - hideBackgroundOnly: false
    $name: Hide background only (keep icons visible)
    $description: Forces the taskbar surface fully transparent while leaving icons and text intact.
  - cornerRadius: 0
    $name: Corner radius (px)
    $description: Set to 0 to disable rounded corners. Typical modern values are 8-14.
  - enableFloating: false
    $name: Enable floating taskbar margins
    $description: Insets the taskbar from the screen edges using the margins below.
  - marginHorizontal: 10
    $name: Horizontal margin (px)
    $description: Left and right inset when floating mode is enabled.
  - marginBottom: 6
    $name: Edge margin (px)
    $description: Distance from the nearest screen edge when floating mode is enabled.
  - enableBorder: false
    $name: Enable thin border line
    $description: Draws a subtle accent line along the taskbar edge.
  - borderColor: "#40FFFFFF"
    $name: Border color (hex RGB or ARGB)
    $description: Hex color for the thin border line.
  - borderThickness: 1
    $name: Border thickness (px)
    $description: Thickness of the border line (1-4 px recommended).
  $name: Modern look options
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>
#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

// ---------------------------------------------------------------------------
// Undocumented SetWindowCompositionAttribute definitions
// ---------------------------------------------------------------------------

enum ACCENT_STATE : int {
    ACCENT_DISABLED = 0,
    ACCENT_ENABLE_GRADIENT = 1,
    ACCENT_ENABLE_TRANSPARENTGRADIENT = 2,
    ACCENT_ENABLE_BLURBEHIND = 3,
    ACCENT_ENABLE_ACRYLICBLURBEHIND = 4,
    ACCENT_ENABLE_HOSTBACKDROP = 5,
    ACCENT_INVALID_STATE = 6
};

struct ACCENT_POLICY {
    ACCENT_STATE AccentState;
    DWORD AccentFlags;
    DWORD GradientColor;  // 0xAABBGGRR
    DWORD AnimationId;
};

enum WINDOWCOMPOSITIONATTRIB : int {
    WCA_ACCENT_POLICY = 19
};

struct WINDOWCOMPOSITIONATTRIBDATA {
    WINDOWCOMPOSITIONATTRIB Attrib;
    PVOID pvData;
    SIZE_T cbData;
};

using PFN_SetWindowCompositionAttribute = BOOL(WINAPI*)(HWND, WINDOWCOMPOSITIONATTRIBDATA*);

static PFN_SetWindowCompositionAttribute g_SetWindowCompositionAttribute = nullptr;

// ---------------------------------------------------------------------------
// Configuration & State structures
// ---------------------------------------------------------------------------

enum class AppearanceMode {
    Normal,
    Clear,
    Blur,
    Acrylic,
    Opaque
};

struct StateStyle {
    bool enabled = true;
    AppearanceMode mode = AppearanceMode::Normal;
    COLORREF rgb = RGB(30, 30, 46);  // BGR internal Windows COLORREF
    uint8_t opacity = 140;
    bool colorHasAlpha = false;
    uint8_t colorAlpha = 255;
};

struct ModSettings {
    StateStyle defaultState;
    StateStyle maximizedState;
    StateStyle startMenuState;
    StateStyle taskViewSearchState;

    bool hideBackgroundOnly = false;
    int cornerRadius = 0;

    bool enableFloating = false;
    int marginHorizontal = 10;
    int marginBottom = 6;

    bool enableBorder = false;
    COLORREF borderRgb = RGB(255, 255, 255);
    uint8_t borderAlpha = 64;
    int borderThickness = 1;
};

struct TaskbarWindowInfo {
    HWND hwnd = nullptr;
    RECT originalRect{};
    bool hasOriginalRect = false;
    bool isSubclassed = false;
    HMONITOR lastMonitor = nullptr;
    int lastWidth = 0;
    int lastHeight = 0;
    bool isPrimary = false;
};

static constexpr UINT_PTR kSubclassId = 0x57313054;  // 'W10T'
static constexpr UINT WM_APP_REFRESH_STYLE = WM_APP + 0x412;
static constexpr UINT WM_APP_UNSUBCLASS = WM_APP + 0x413;

static std::mutex g_mutex;
static ModSettings g_settings;
static std::unordered_map<HWND, TaskbarWindowInfo> g_taskbars;

static std::atomic<bool> g_uninitializing{false};
static HANDLE g_workerThread = nullptr;
static DWORD g_workerThreadId = 0;
static HWINEVENTHOOK g_foregroundHook = nullptr;
static HWINEVENTHOOK g_locationHook = nullptr;
static UINT g_taskbarCreatedMsg = 0;
static std::atomic<DWORD> g_pendingRefreshTick{0};

// ---------------------------------------------------------------------------
// Parsing helpers
// ---------------------------------------------------------------------------

static AppearanceMode ParseMode(PCWSTR str) {
    if (!str) {
        return AppearanceMode::Normal;
    }
    if (_wcsicmp(str, L"clear") == 0) {
        return AppearanceMode::Clear;
    }
    if (_wcsicmp(str, L"blur") == 0) {
        return AppearanceMode::Blur;
    }
    if (_wcsicmp(str, L"acrylic") == 0) {
        return AppearanceMode::Acrylic;
    }
    if (_wcsicmp(str, L"opaque") == 0) {
        return AppearanceMode::Opaque;
    }
    return AppearanceMode::Normal;
}

static bool ParseHexColor(PCWSTR str, COLORREF* outRgb, uint8_t* outAlpha, bool* outHasAlpha) {
    if (!str || !outRgb) {
        return false;
    }

    // Skip whitespace and optional '#' or '0x'
    while (*str == L' ' || *str == L'\t') {
        str++;
    }
    if (*str == L'#') {
        str++;
    } else if (str[0] == L'0' && (str[1] == L'x' || str[1] == L'X')) {
        str += 2;
    }

    size_t len = wcslen(str);
    while (len > 0 && (str[len - 1] == L' ' || str[len - 1] == L'\t')) {
        len--;
    }

    if (len != 6 && len != 8) {
        return false;
    }

    uint32_t value = 0;
    for (size_t i = 0; i < len; i++) {
        wchar_t c = str[i];
        uint32_t digit = 0;
        if (c >= L'0' && c <= L'9') {
            digit = c - L'0';
        } else if (c >= L'a' && c <= L'f') {
            digit = 10 + (c - L'a');
        } else if (c >= L'A' && c <= L'F') {
            digit = 10 + (c - L'A');
        } else {
            return false;
        }
        value = (value << 4) | digit;
    }

    uint8_t a = 255;
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    bool hasAlpha = false;

    if (len == 8) {
        a = static_cast<uint8_t>((value >> 24) & 0xFF);
        r = static_cast<uint8_t>((value >> 16) & 0xFF);
        g = static_cast<uint8_t>((value >> 8) & 0xFF);
        b = static_cast<uint8_t>(value & 0xFF);
        hasAlpha = true;
    } else {
        r = static_cast<uint8_t>((value >> 16) & 0xFF);
        g = static_cast<uint8_t>((value >> 8) & 0xFF);
        b = static_cast<uint8_t>(value & 0xFF);
    }

    *outRgb = RGB(r, g, b);
    if (outAlpha) {
        *outAlpha = a;
    }
    if (outHasAlpha) {
        *outHasAlpha = hasAlpha;
    }
    return true;
}

static uint8_t ClampByte(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return static_cast<uint8_t>(v);
}

static DWORD MakeAbgrColor(COLORREF rgb, uint8_t alpha) {
    uint8_t r = GetRValue(rgb);
    uint8_t g = GetGValue(rgb);
    uint8_t b = GetBValue(rgb);
    return (static_cast<DWORD>(alpha) << 24) |
           (static_cast<DWORD>(b) << 16) |
           (static_cast<DWORD>(g) << 8) |
           static_cast<DWORD>(r);
}

static void LoadStateSettings(StateStyle& state, PCWSTR prefix, bool hasEnabledToggle) {
    wchar_t key[128];

    if (hasEnabledToggle) {
        swprintf_s(key, L"%s.enabled", prefix);
        state.enabled = Wh_GetIntSetting(key) != 0;
    } else {
        state.enabled = true;
    }

    swprintf_s(key, L"%s.mode", prefix);
    PCWSTR modeStr = Wh_GetStringSetting(key);
    state.mode = ParseMode(modeStr);
    Wh_FreeStringSetting(modeStr);

    swprintf_s(key, L"%s.tintColor", prefix);
    PCWSTR colorStr = Wh_GetStringSetting(key);
    if (!ParseHexColor(colorStr, &state.rgb, &state.colorAlpha, &state.colorHasAlpha)) {
        Wh_Log(L"Invalid color string for %s: '%s', using fallback.", key, colorStr ? colorStr : L"(null)");
        state.rgb = RGB(30, 30, 46);
        state.colorHasAlpha = false;
        state.colorAlpha = 255;
    }
    Wh_FreeStringSetting(colorStr);

    swprintf_s(key, L"%s.opacity", prefix);
    state.opacity = ClampByte(Wh_GetIntSetting(key));
}

static void LoadSettings() {
    ModSettings s;
    LoadStateSettings(s.defaultState, L"defaultState", false);
    LoadStateSettings(s.maximizedState, L"maximizedState", true);
    LoadStateSettings(s.startMenuState, L"startMenuState", true);
    LoadStateSettings(s.taskViewSearchState, L"taskViewSearchState", true);

    s.hideBackgroundOnly = Wh_GetIntSetting(L"appearance.hideBackgroundOnly") != 0;

    int radius = Wh_GetIntSetting(L"appearance.cornerRadius");
    s.cornerRadius = radius < 0 ? 0 : (radius > 64 ? 64 : radius);

    s.enableFloating = Wh_GetIntSetting(L"appearance.enableFloating") != 0;
    s.marginHorizontal = Wh_GetIntSetting(L"appearance.marginHorizontal");
    if (s.marginHorizontal < 0) s.marginHorizontal = 0;
    if (s.marginHorizontal > 200) s.marginHorizontal = 200;

    s.marginBottom = Wh_GetIntSetting(L"appearance.marginBottom");
    if (s.marginBottom < 0) s.marginBottom = 0;
    if (s.marginBottom > 100) s.marginBottom = 100;

    s.enableBorder = Wh_GetIntSetting(L"appearance.enableBorder") != 0;

    PCWSTR borderColorStr = Wh_GetStringSetting(L"appearance.borderColor");
    bool hasAlpha = false;
    if (!ParseHexColor(borderColorStr, &s.borderRgb, &s.borderAlpha, &hasAlpha)) {
        s.borderRgb = RGB(255, 255, 255);
        s.borderAlpha = 64;
    } else if (!hasAlpha) {
        s.borderAlpha = 180;
    }
    Wh_FreeStringSetting(borderColorStr);

    int thickness = Wh_GetIntSetting(L"appearance.borderThickness");
    s.borderThickness = thickness < 1 ? 1 : (thickness > 8 ? 8 : thickness);

    std::lock_guard<std::mutex> lock(g_mutex);
    g_settings = s;
}

// ---------------------------------------------------------------------------
// Dynamic state detection
// ---------------------------------------------------------------------------

static bool IsShellOverlayWindow(HWND hwnd, bool* outIsStart, bool* outIsTaskViewOrSearch) {
    if (!hwnd || !IsWindowVisible(hwnd)) {
        return false;
    }

    wchar_t className[128] = {};
    if (GetClassNameW(hwnd, className, ARRAYSIZE(className)) == 0) {
        return false;
    }

    if (wcscmp(className, L"Windows.UI.Core.CoreWindow") == 0) {
        wchar_t title[128] = {};
        GetWindowTextW(hwnd, title, ARRAYSIZE(title));

        if (_wcsicmp(title, L"Start") == 0 ||
            _wcsicmp(title, L"Jump List") == 0) {
            if (outIsStart) *outIsStart = true;
            return true;
        }
        if (_wcsicmp(title, L"Search") == 0 ||
            _wcsicmp(title, L"Cortana") == 0 ||
            _wcsicmp(title, L"Task View") == 0) {
            if (outIsTaskViewOrSearch) *outIsTaskViewOrSearch = true;
            return true;
        }
    } else if (wcscmp(className, L"MultitaskingViewFrame") == 0 ||
               wcscmp(className, L"Windows.Internal.Shell.TabProxyWindow") == 0) {
        if (outIsTaskViewOrSearch) *outIsTaskViewOrSearch = true;
        return true;
    }

    return false;
}

struct MaximizedEnumData {
    HMONITOR targetMonitor;
    bool found;
};

static BOOL CALLBACK EnumMaximizedWindowsProc(HWND hwnd, LPARAM lParam) {
    auto* data = reinterpret_cast<MaximizedEnumData*>(lParam);
    if (!hwnd || !IsWindowVisible(hwnd) || IsIconic(hwnd)) {
        return TRUE;
    }

    if (!IsZoomed(hwnd)) {
        return TRUE;
    }

    LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (exStyle & WS_EX_TOOLWINDOW) {
        return TRUE;
    }

    // Ignore cloaked windows (UWP suspended windows, other virtual desktops)
    BOOL cloaked = FALSE;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked) {
        return TRUE;
    }

    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    if (mon == data->targetMonitor) {
        wchar_t className[64] = {};
        GetClassNameW(hwnd, className, ARRAYSIZE(className));
        if (wcscmp(className, L"Progman") != 0 &&
            wcscmp(className, L"WorkerW") != 0 &&
            wcscmp(className, L"Shell_TrayWnd") != 0 &&
            wcscmp(className, L"Shell_SecondaryTrayWnd") != 0) {
            data->found = true;
            return FALSE;
        }
    }
    return TRUE;
}

static bool IsAnyWindowMaximizedOnMonitor(HMONITOR monitor) {
    if (!monitor) {
        return false;
    }
    MaximizedEnumData data{monitor, false};
    EnumWindows(EnumMaximizedWindowsProc, reinterpret_cast<LPARAM>(&data));
    return data.found;
}

static StateStyle ResolveEffectiveStyle(HWND taskbarHwnd, const ModSettings& settings) {
    if (settings.hideBackgroundOnly) {
        StateStyle clearStyle;
        clearStyle.mode = AppearanceMode::Clear;
        clearStyle.rgb = RGB(0, 0, 0);
        clearStyle.opacity = 0;
        return clearStyle;
    }

    HWND fg = GetForegroundWindow();
    bool isStart = false;
    bool isTaskViewOrSearch = false;

    if (fg && IsShellOverlayWindow(fg, &isStart, &isTaskViewOrSearch)) {
        if (isStart && settings.startMenuState.enabled) {
            return settings.startMenuState;
        }
        if (isTaskViewOrSearch && settings.taskViewSearchState.enabled) {
            return settings.taskViewSearchState;
        }
    }

    if (settings.maximizedState.enabled) {
        HMONITOR mon = MonitorFromWindow(taskbarHwnd, MONITOR_DEFAULTTONEAREST);
        if (IsAnyWindowMaximizedOnMonitor(mon)) {
            return settings.maximizedState;
        }
    }

    return settings.defaultState;
}

// ---------------------------------------------------------------------------
// Accent / Geometry / Border application
// ---------------------------------------------------------------------------

static void ApplyAccentPolicy(HWND hwnd, const StateStyle& style) {
    if (!g_SetWindowCompositionAttribute || !hwnd || !IsWindow(hwnd)) {
        return;
    }

    ACCENT_POLICY policy{};
    policy.AccentFlags = 2;  // Draw all borders / standard flag used by TranslucentTB
    policy.AnimationId = 0;

    switch (style.mode) {
        case AppearanceMode::Normal:
            policy.AccentState = ACCENT_DISABLED;
            policy.GradientColor = 0;
            policy.AccentFlags = 0;
            break;

        case AppearanceMode::Clear:
            policy.AccentState = ACCENT_ENABLE_TRANSPARENTGRADIENT;
            policy.GradientColor = 0x00000000;
            break;

        case AppearanceMode::Blur:
            policy.AccentState = ACCENT_ENABLE_BLURBEHIND;
            policy.GradientColor = MakeAbgrColor(style.rgb, style.opacity);
            break;

        case AppearanceMode::Acrylic:
            policy.AccentState = ACCENT_ENABLE_ACRYLICBLURBEHIND;
            // On Windows 10, alpha == 0 with ACRYLICBLURBEHIND can fall back to opaque/glitchy.
            policy.GradientColor = MakeAbgrColor(style.rgb, style.opacity == 0 ? 1 : style.opacity);
            break;

        case AppearanceMode::Opaque:
            policy.AccentState = ACCENT_ENABLE_GRADIENT;
            policy.GradientColor = MakeAbgrColor(style.rgb, 255);
            break;
    }

    WINDOWCOMPOSITIONATTRIBDATA data{};
    data.Attrib = WCA_ACCENT_POLICY;
    data.pvData = &policy;
    data.cbData = sizeof(policy);

    if (!g_SetWindowCompositionAttribute(hwnd, &data)) {
        Wh_Log(L"SetWindowCompositionAttribute failed for hwnd %p (err=%lu)", hwnd, GetLastError());
    }
}

static void ResetAccentPolicy(HWND hwnd) {
    if (!g_SetWindowCompositionAttribute || !hwnd || !IsWindow(hwnd)) {
        return;
    }

    ACCENT_POLICY policy{};
    policy.AccentState = ACCENT_DISABLED;
    policy.AccentFlags = 0;
    policy.GradientColor = 0;
    policy.AnimationId = 0;

    WINDOWCOMPOSITIONATTRIBDATA data{};
    data.Attrib = WCA_ACCENT_POLICY;
    data.pvData = &policy;
    data.cbData = sizeof(policy);

    g_SetWindowCompositionAttribute(hwnd, &data);
}

static void ApplyCornerRadius(HWND hwnd, int radius) {
    if (!hwnd || !IsWindow(hwnd)) {
        return;
    }

    if (radius <= 0) {
        SetWindowRgn(hwnd, nullptr, TRUE);
        return;
    }

    RECT rc{};
    if (!GetWindowRect(hwnd, &rc)) {
        return;
    }

    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) {
        return;
    }

    int diameter = radius * 2;
    HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, h + 1, diameter, diameter);
    if (!rgn) {
        Wh_Log(L"CreateRoundRectRgn failed for hwnd %p", hwnd);
        return;
    }

    // SetWindowRgn takes ownership of rgn on success.
    if (!SetWindowRgn(hwnd, rgn, TRUE)) {
        DeleteObject(rgn);
        Wh_Log(L"SetWindowRgn failed for hwnd %p", hwnd);
    }
}

static void ApplyFloatingMargins(HWND hwnd, TaskbarWindowInfo& info, const ModSettings& settings) {
    if (!hwnd || !IsWindow(hwnd)) {
        return;
    }

    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi)) {
        return;
    }

    RECT curRect{};
    if (!GetWindowRect(hwnd, &curRect)) {
        return;
    }

    if (!info.hasOriginalRect || info.lastMonitor != mon) {
        info.originalRect = curRect;
        info.lastMonitor = mon;
        info.hasOriginalRect = true;
    }

    if (!settings.enableFloating) {
        // Restore original position/size if we previously moved it.
        if (info.hasOriginalRect &&
            (curRect.left != info.originalRect.left ||
             curRect.top != info.originalRect.top ||
             curRect.right != info.originalRect.right ||
             curRect.bottom != info.originalRect.bottom)) {
            int origW = info.originalRect.right - info.originalRect.left;
            int origH = info.originalRect.bottom - info.originalRect.top;
            SetWindowPos(hwnd, nullptr,
                         info.originalRect.left, info.originalRect.top,
                         origW, origH,
                         SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        }
        return;
    }

    const RECT& monRect = mi.rcMonitor;
    int origW = info.originalRect.right - info.originalRect.left;
    int origH = info.originalRect.bottom - info.originalRect.top;

    // Detect horizontal vs vertical taskbar orientation.
    bool isHorizontal = origW >= origH;

    int targetX = info.originalRect.left;
    int targetY = info.originalRect.top;
    int targetW = origW;
    int targetH = origH;

    if (isHorizontal) {
        int maxHInset = (origW - 200) / 2;
        int hInset = settings.marginHorizontal < maxHInset ? settings.marginHorizontal : (maxHInset > 0 ? maxHInset : 0);
        targetX = monRect.left + hInset;
        targetW = (monRect.right - monRect.left) - (hInset * 2);

        bool atBottom = info.originalRect.bottom >= monRect.bottom - 4;
        if (atBottom) {
            targetY = monRect.bottom - origH - settings.marginBottom;
        } else {
            targetY = monRect.top + settings.marginBottom;
        }
    } else {
        int maxVInset = (origH - 200) / 2;
        int vInset = settings.marginHorizontal < maxVInset ? settings.marginHorizontal : (maxVInset > 0 ? maxVInset : 0);
        targetY = monRect.top + vInset;
        targetH = (monRect.bottom - monRect.top) - (vInset * 2);

        bool atRight = info.originalRect.right >= monRect.right - 4;
        if (atRight) {
            targetX = monRect.right - origW - settings.marginBottom;
        } else {
            targetX = monRect.left + settings.marginBottom;
        }
    }

    if (curRect.left != targetX || curRect.top != targetY ||
        (curRect.right - curRect.left) != targetW ||
        (curRect.bottom - curRect.top) != targetH) {
        SetWindowPos(hwnd, nullptr,
                     targetX, targetY, targetW, targetH,
                     SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
    }
}

static void DrawTaskbarBorder(HWND hwnd, const ModSettings& settings) {
    if (!settings.enableBorder || !hwnd || !IsWindow(hwnd)) {
        return;
    }

    RECT rc{};
    if (!GetClientRect(hwnd, &rc)) {
        return;
    }

    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) {
        return;
    }

    HDC hdc = GetWindowDC(hwnd);
    if (!hdc) {
        return;
    }

    // Simple alpha-blended solid brush along the top edge (or full border if rounded).
    HPEN pen = CreatePen(PS_SOLID, settings.borderThickness, settings.borderRgb);
    if (pen) {
        HGDIOBJ oldPen = SelectObject(hdc, pen);
        HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));

        if (settings.cornerRadius > 0) {
            int diameter = settings.cornerRadius * 2;
            RoundRect(hdc, 0, 0, w, h, diameter, diameter);
        } else {
            int y = settings.borderThickness / 2;
            MoveToEx(hdc, 0, y, nullptr);
            LineTo(hdc, w, y);
        }

        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(pen);
    }

    ReleaseDC(hwnd, hdc);
}

static void ApplyAllToTaskbar(HWND hwnd) {
    if (g_uninitializing.load() || !hwnd || !IsWindow(hwnd)) {
        return;
    }

    ModSettings settings;
    TaskbarWindowInfo infoCopy;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        settings = g_settings;
        auto it = g_taskbars.find(hwnd);
        if (it == g_taskbars.end()) {
            return;
        }
        ApplyFloatingMargins(hwnd, it->second, settings);
        infoCopy = it->second;
    }

    StateStyle effective = ResolveEffectiveStyle(hwnd, settings);
    ApplyAccentPolicy(hwnd, effective);
    ApplyCornerRadius(hwnd, settings.cornerRadius);
    if (settings.enableBorder) {
        DrawTaskbarBorder(hwnd, settings);
    }
}

static void RestoreTaskbarWindow(HWND hwnd, const TaskbarWindowInfo& info) {
    if (!hwnd || !IsWindow(hwnd)) {
        return;
    }

    ResetAccentPolicy(hwnd);
    SetWindowRgn(hwnd, nullptr, TRUE);

    if (info.hasOriginalRect) {
        int origW = info.originalRect.right - info.originalRect.left;
        int origH = info.originalRect.bottom - info.originalRect.top;
        SetWindowPos(hwnd, nullptr,
                     info.originalRect.left, info.originalRect.top,
                     origW, origH,
                     SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
    }

    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

// ---------------------------------------------------------------------------
// Subclass procedure (runs on the taskbar's owning thread)
// ---------------------------------------------------------------------------

static LRESULT CALLBACK TaskbarSubclassProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                            UINT_PTR uIdSubclass, DWORD_PTR dwRefData) {
    if (uMsg == WM_APP_UNSUBCLASS) {
        RemoveWindowSubclass(hwnd, TaskbarSubclassProc, uIdSubclass);
        std::lock_guard<std::mutex> lock(g_mutex);
        auto it = g_taskbars.find(hwnd);
        if (it != g_taskbars.end()) {
            it->second.isSubclassed = false;
        }
        return 0;
    }

    if (uMsg == WM_APP_REFRESH_STYLE) {
        ApplyAllToTaskbar(hwnd);
        return 0;
    }

    if (g_taskbarCreatedMsg != 0 && uMsg == g_taskbarCreatedMsg) {
        LRESULT res = DefSubclassProc(hwnd, uMsg, wParam, lParam);
        ApplyAllToTaskbar(hwnd);
        return res;
    }

    LRESULT res = DefSubclassProc(hwnd, uMsg, wParam, lParam);

    if (g_uninitializing.load()) {
        return res;
    }

    switch (uMsg) {
        case WM_DWMCOMPOSITIONCHANGED:
        case WM_THEMECHANGED:
        case WM_DISPLAYCHANGE:
        case WM_SETTINGCHANGE:
            ApplyAllToTaskbar(hwnd);
            break;

        case WM_SIZE:
        case WM_WINDOWPOSCHANGED: {
            ModSettings settings;
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                settings = g_settings;
            }
            if (settings.cornerRadius > 0) {
                ApplyCornerRadius(hwnd, settings.cornerRadius);
            }
            StateStyle effective = ResolveEffectiveStyle(hwnd, settings);
            ApplyAccentPolicy(hwnd, effective);
            break;
        }

        case WM_PAINT:
        case WM_NCPAINT: {
            ModSettings settings;
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                settings = g_settings;
            }
            if (settings.enableBorder) {
                DrawTaskbarBorder(hwnd, settings);
            }
            break;
        }

        case WM_NCDESTROY: {
            RemoveWindowSubclass(hwnd, TaskbarSubclassProc, uIdSubclass);
            std::lock_guard<std::mutex> lock(g_mutex);
            g_taskbars.erase(hwnd);
            break;
        }
    }

    return res;
}

// ---------------------------------------------------------------------------
// Taskbar discovery & tracking
// ---------------------------------------------------------------------------

static void TrackTaskbarWindow(HWND hwnd, bool isPrimary) {
    if (!hwnd || !IsWindow(hwnd)) {
        return;
    }

    bool needSubclass = false;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        auto& info = g_taskbars[hwnd];
        info.hwnd = hwnd;
        info.isPrimary = isPrimary;
        if (!info.hasOriginalRect) {
            RECT rc{};
            if (GetWindowRect(hwnd, &rc)) {
                info.originalRect = rc;
                info.lastMonitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
                info.hasOriginalRect = true;
            }
        }
        if (!info.isSubclassed) {
            needSubclass = true;
        }
    }

    // SetWindowSubclass must be called on the window's owning thread.
    if (needSubclass && GetWindowThreadProcessId(hwnd, nullptr) == GetCurrentThreadId()) {
        if (SetWindowSubclass(hwnd, TaskbarSubclassProc, kSubclassId, 0)) {
            std::lock_guard<std::mutex> lock(g_mutex);
            auto it = g_taskbars.find(hwnd);
            if (it != g_taskbars.end()) {
                it->second.isSubclassed = true;
            }
        } else {
            Wh_Log(L"SetWindowSubclass failed for hwnd %p", hwnd);
        }
    }

    ApplyAllToTaskbar(hwnd);
}

static BOOL CALLBACK EnumSecondaryTaskbarsProc(HWND hwnd, LPARAM lParam) {
    auto* found = reinterpret_cast<std::vector<HWND>*>(lParam);
    wchar_t className[64] = {};
    if (GetClassNameW(hwnd, className, ARRAYSIZE(className)) > 0) {
        if (wcscmp(className, L"Shell_SecondaryTrayWnd") == 0) {
            found->push_back(hwnd);
        }
    }
    return TRUE;
}

static void RefreshAllTaskbars() {
    if (g_uninitializing.load()) {
        return;
    }

    HWND primary = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (primary) {
        TrackTaskbarWindow(primary, true);
    }

    std::vector<HWND> secondaries;
    EnumWindows(EnumSecondaryTaskbarsProc, reinterpret_cast<LPARAM>(&secondaries));
    for (HWND sec : secondaries) {
        TrackTaskbarWindow(sec, false);
    }

    // Prune destroyed handles.
    std::lock_guard<std::mutex> lock(g_mutex);
    for (auto it = g_taskbars.begin(); it != g_taskbars.end();) {
        if (!IsWindow(it->first)) {
            it = g_taskbars.erase(it);
        } else {
            ++it;
        }
    }
}

static void PostRefreshToAllTaskbars() {
    std::vector<HWND> hwnds;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        for (const auto& kv : g_taskbars) {
            hwnds.push_back(kv.first);
        }
    }

    for (HWND hwnd : hwnds) {
        if (IsWindow(hwnd)) {
            PostMessageW(hwnd, WM_APP_REFRESH_STYLE, 0, 0);
        }
    }
}

// ---------------------------------------------------------------------------
// WinEventHook worker thread (no busy polling)
// ---------------------------------------------------------------------------

static void CALLBACK WinEventProc(HWINEVENTHOOK hWinEventHook, DWORD event, HWND hwnd,
                                  LONG idObject, LONG idChild, DWORD dwEventThread,
                                  DWORD dwmsEventTime) {
    if (g_uninitializing.load()) {
        return;
    }

    if (event == EVENT_SYSTEM_FOREGROUND) {
        RefreshAllTaskbars();
        return;
    }

    if (event == EVENT_OBJECT_LOCATIONCHANGE && idObject == OBJID_WINDOW && hwnd) {
        // Throttle rapid resize/move location events.
        DWORD now = GetTickCount();
        DWORD last = g_pendingRefreshTick.load();
        if (now - last >= 100) {
            g_pendingRefreshTick.store(now);
            if (IsZoomed(hwnd) || IsIconic(hwnd)) {
                RefreshAllTaskbars();
            }
        }
    }
}

static DWORD WINAPI WorkerThreadProc(LPVOID lpParam) {
    MSG msg{};
    // Force message queue creation before signaling.
    PeekMessageW(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE);

    g_foregroundHook = SetWinEventHook(
        EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND,
        nullptr, WinEventProc, 0, 0,
        WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    if (!g_foregroundHook) {
        Wh_Log(L"Failed to install EVENT_SYSTEM_FOREGROUND WinEventHook (err=%lu)", GetLastError());
    }

    g_locationHook = SetWinEventHook(
        EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE,
        nullptr, WinEventProc, 0, 0,
        WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    if (!g_locationHook) {
        Wh_Log(L"Failed to install EVENT_OBJECT_LOCATIONCHANGE WinEventHook (err=%lu)", GetLastError());
    }

    RefreshAllTaskbars();

    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_APP_REFRESH_STYLE) {
            RefreshAllTaskbars();
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_foregroundHook) {
        UnhookWinEvent(g_foregroundHook);
        g_foregroundHook = nullptr;
    }
    if (g_locationHook) {
        UnhookWinEvent(g_locationHook);
        g_locationHook = nullptr;
    }

    return 0;
}

// ---------------------------------------------------------------------------
// Windhawk Mod Lifecycle
// ---------------------------------------------------------------------------

BOOL Wh_ModInit() {
    Wh_Log(L"Initializing Windows 10 Taskbar Styler v1.0.0");

    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) {
        Wh_Log(L"Failed to get user32.dll handle");
        return FALSE;
    }

    g_SetWindowCompositionAttribute = reinterpret_cast<PFN_SetWindowCompositionAttribute>(
        GetProcAddress(user32, "SetWindowCompositionAttribute"));
    if (!g_SetWindowCompositionAttribute) {
        Wh_Log(L"SetWindowCompositionAttribute not found in user32.dll");
        return FALSE;
    }

    g_taskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");
    g_uninitializing.store(false);

    LoadSettings();
    RefreshAllTaskbars();

    g_workerThread = CreateThread(nullptr, 0, WorkerThreadProc, nullptr, 0, &g_workerThreadId);
    if (!g_workerThread) {
        Wh_Log(L"Failed to create worker thread (err=%lu)", GetLastError());
        return FALSE;
    }

    return TRUE;
}

void Wh_ModUninit() {
    Wh_Log(L"Uninitializing Windows 10 Taskbar Styler");
    g_uninitializing.store(true);

    if (g_workerThread) {
        PostThreadMessageW(g_workerThreadId, WM_QUIT, 0, 0);
        WaitForSingleObject(g_workerThread, 3000);
        CloseHandle(g_workerThread);
        g_workerThread = nullptr;
        g_workerThreadId = 0;
    }

    std::unordered_map<HWND, TaskbarWindowInfo> snapshot;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        snapshot = g_taskbars;
        g_taskbars.clear();
    }

    for (const auto& kv : snapshot) {
        HWND hwnd = kv.first;
        const TaskbarWindowInfo& info = kv.second;
        if (!IsWindow(hwnd)) {
            continue;
        }
        if (info.isSubclassed) {
            SendMessageTimeoutW(hwnd, WM_APP_UNSUBCLASS, 0, 0, SMTO_ABORTIFHUNG, 500, nullptr);
        }
        RestoreTaskbarWindow(hwnd, info);
    }
}

void Wh_ModSettingsChanged() {
    Wh_Log(L"Settings changed, reapplying Windows 10 Taskbar Styler");
    LoadSettings();
    PostRefreshToAllTaskbars();
    if (g_workerThreadId != 0) {
        PostThreadMessageW(g_workerThreadId, WM_APP_REFRESH_STYLE, 0, 0);
    }
}
