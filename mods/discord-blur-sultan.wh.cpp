// ==WindhawkMod==
// @id              discord-blur-sultan
// @name            Discord Blur [Sultan]
// @description     Gives Discord (with Vencord's acrylic material) the same clear blur as File Explorer
// @version         1.0.0
// @author          Sultan
// @include         Discord.exe
// @compilerOptions -ldwmapi -luser32
// @license         GPL-3.0
// ==/WindhawkMod==

// Copyright (C) 2026 Sultan. GNU General Public License v3.0, see LICENSE.

// ==WindhawkModReadme==
/*
# Discord Blur [Sultan]

Replaces the thick Windows acrylic of the Discord window by the clear blur that
ExplorerBlurMica uses. Needs Vencord's "windowsMaterial: acrylic" and the
see-through style in QuickCSS. The darkness is set there.
*/
// ==/WindhawkModReadme==

#include <windows.h>
#include <dwmapi.h>

struct AccentPolicy {
    int state, flags;
    DWORD color;
    int animation;
};
struct CompositionData {
    int attribute;
    void* data;
    SIZE_T size;
};

static const DWORD kBackdropAttribute = 38;  // DWMWA_SYSTEMBACKDROP_TYPE

using SetAttribute_t = decltype(&DwmSetWindowAttribute);
using Extend_t = decltype(&DwmExtendFrameIntoClientArea);
static SetAttribute_t SetAttribute_Original;
static Extend_t Extend_Original;

static void SetAccent(HWND hwnd, int state) {
    using Set_t = BOOL(WINAPI*)(HWND, CompositionData*);
    static Set_t set = (Set_t)GetProcAddress(GetModuleHandleW(L"user32.dll"),
                                             "SetWindowCompositionAttribute");
    AccentPolicy accent{state, 0, 0, 0};
    CompositionData data{19, &accent, sizeof(accent)};
    if (set) {
        set(hwnd, &data);
    }
}

static const wchar_t kProp[] = L"SultanDiscordBlur";

static void Apply(HWND hwnd) {
    SetPropW(hwnd, kProp, (HANDLE)1);
    int none = DWMSBT_NONE;
    SetAttribute_Original(hwnd, kBackdropAttribute, &none, sizeof(none));
    MARGINS margins{};
    Extend_Original(hwnd, &margins);
    SetAccent(hwnd, 3);  // Blur behind
}

static HRESULT WINAPI SetAttribute_Hook(HWND hwnd, DWORD attribute,
                                        LPCVOID value, DWORD size) {
    if (attribute == kBackdropAttribute && value && size == sizeof(int) &&
        *(const int*)value == DWMSBT_TRANSIENTWINDOW) {
        Apply(hwnd);
        return S_OK;
    }
    return SetAttribute_Original(hwnd, attribute, value, size);
}

static HRESULT WINAPI Extend_Hook(HWND hwnd, const MARGINS* margins) {
    MARGINS none{};
    return Extend_Original(hwnd, GetPropW(hwnd, kProp) ? &none : margins);
}

static BOOL CALLBACK EnumProc(HWND hwnd, LPARAM apply) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != GetCurrentProcessId()) {
        return TRUE;
    }
    if (apply) {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        if (IsWindowVisible(hwnd) && (style & WS_MINIMIZEBOX) &&
            (ex & WS_EX_NOREDIRECTIONBITMAP) && !GetWindow(hwnd, GW_OWNER)) {
            Apply(hwnd);
        }
    } else if (RemovePropW(hwnd, kProp)) {
        SetAccent(hwnd, 0);
        MARGINS margins{-1, -1, -1, -1};
        DwmExtendFrameIntoClientArea(hwnd, &margins);
        int acrylic = DWMSBT_TRANSIENTWINDOW;
        DwmSetWindowAttribute(hwnd, kBackdropAttribute, &acrylic,
                              sizeof(acrylic));
    }
    return TRUE;
}

BOOL Wh_ModInit() {
    HMODULE dwm = LoadLibraryExW(L"dwmapi.dll", nullptr,
                                 LOAD_LIBRARY_SEARCH_SYSTEM32);
    void* set = dwm ? (void*)GetProcAddress(dwm, "DwmSetWindowAttribute")
                    : nullptr;
    void* extend =
        dwm ? (void*)GetProcAddress(dwm, "DwmExtendFrameIntoClientArea")
            : nullptr;
    return set && extend &&
           Wh_SetFunctionHook(set, (void*)SetAttribute_Hook,
                              (void**)&SetAttribute_Original) &&
           Wh_SetFunctionHook(extend, (void*)Extend_Hook,
                              (void**)&Extend_Original);
}

void Wh_ModAfterInit() {
    EnumWindows(EnumProc, 1);
}

// Runs after the hooks are gone.
void Wh_ModUninit() {
    EnumWindows(EnumProc, 0);
}
