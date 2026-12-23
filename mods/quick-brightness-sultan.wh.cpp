// ==WindhawkMod==
// @id              quick-brightness-sultan
// @name            Quick Settings Brightness [Sultan]
// @description     Adds the monitor's brightness above the volume in the Windows 11 quick settings
// @version         1.0.4
// @author          Sultan
// @include         ShellHost.exe
// @architecture    x86-64
// @compilerOptions -lole32 -loleaut32 -lruntimeobject -luser32 -ldxva2
// @license         GPL-3.0
// ==/WindhawkMod==

// Copyright (C) 2026 Sultan. GNU General Public License v3.0, see LICENSE.
// Parts follow the code of m417z's Windhawk mods and TranslucentTB (both GPL-3.0).

// ==WindhawkModReadme==
/*
# Quick Settings Brightness [Sultan]

Adds a brightness slider for the external monitor (DDC/CI) above the volume
slider of the Windows 11 quick settings. If Twinkle Tray is running together with
the mod "Twinkle Tray Glass [Sultan]", it is told about the new value.
*/
// ==/WindhawkModReadme==

// Access to the window's elements follows the TAP code of m417z's stylers
// (GNU GPL v3), which comes from TranslucentTB.

#include <windhawk_api.h>
#include <windows.h>
#undef GetCurrentTime
#include <initguid.h>
#include <ocidl.h>
#include <xamlom.h>
#include <physicalmonitorenumerationapi.h>
#include <highlevelmonitorconfigurationapi.h>
#include <algorithm>
#include <atomic>
#include <memory>
#include <utility>
#include <cmath>
#include <string>
#include <vector>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.UI.Xaml.Automation.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Controls.Primitives.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.h>

namespace wux = winrt::Windows::UI::Xaml;
namespace wuxc = wux::Controls;
namespace wuxm = wux::Media;

static std::atomic<bool> g_unloading;
static constexpr double kStep = 52;            // Height of one more slider row.
static constexpr UINT kTwinkleMessage = 0x8123;  // Known to "Twinkle Tray Glass".

// ---------------------------------------------------------------- the monitor
static HANDLE g_wake;
static std::atomic<int> g_want{-1};
static std::atomic<bool> g_read;
static std::atomic<bool> g_there, g_seen;  // The row is in the panel; the monitor answered and it is visible.
static std::atomic<ULONGLONG> g_touched;
static void Show(int percent);  // From the worker thread.

struct Monitor {
    HANDLE handle;
    DWORD low, high;
};
static std::vector<Monitor> g_monitors;  // Only the worker thread uses it.

static void CloseMonitors() {
    for (auto& m : g_monitors) DestroyPhysicalMonitor(m.handle);
    g_monitors.clear();
}

// Returns the brightness of the first monitor that answers, or -1.
static int OpenMonitors() {
    CloseMonitors();
    std::vector<HMONITOR> screens;
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR h, HDC, LPRECT, LPARAM p) -> BOOL {
        ((std::vector<HMONITOR>*)p)->push_back(h);
        return TRUE;
    }, (LPARAM)&screens);
    int percent = -1;
    for (auto h : screens) {
        DWORD n = 0;
        if (!GetNumberOfPhysicalMonitorsFromHMONITOR(h, &n) || !n) continue;
        std::vector<PHYSICAL_MONITOR> all(n);
        if (!GetPhysicalMonitorsFromHMONITOR(h, n, all.data())) continue;
        for (auto& p : all) {
            DWORD low = 0, now = 0, high = 0;
            bool ok = false;
            for (int i = 0; i < 3 && !ok; i++) {
                if (i) Sleep(60);
                ok = GetMonitorBrightness(p.hPhysicalMonitor, &low, &now, &high) && high > low;
            }
            if (!ok) {
                DestroyPhysicalMonitor(p.hPhysicalMonitor);
                continue;
            }
            g_monitors.push_back({p.hPhysicalMonitor, low, high});
            if (percent < 0) percent = (int)((now - low) * 100.0 / (high - low) + 0.5);
        }
    }
    return percent;
}

static bool SetMonitors(int percent) {
    bool ok = !g_monitors.empty();
    for (auto& m : g_monitors) {
        ok &= !!SetMonitorBrightness(m.handle, m.low + (DWORD)((m.high - m.low) * percent / 100.0 + 0.5));
    }
    return ok;
}

static DWORD WINAPI Work(LPVOID stop) {
    HANDLE events[] = {(HANDLE)stop, g_wake};
    int tell = -1;
    for (;;) {
        DWORD r = MsgWaitForMultipleObjects(2, events, FALSE, tell >= 0 ? 500 : INFINITE, QS_ALLINPUT);
        if (r == WAIT_OBJECT_0) break;
        if (r == WAIT_OBJECT_0 + 2) {
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
            continue;
        }
        if (r == WAIT_TIMEOUT) {
            // The slider rests: Twinkle Tray learns the new value.
            if (HWND w = FindWindowW(L"Chrome_WidgetWin_1", L"Twinkle Tray Panel")) PostMessageW(w, kTwinkleMessage, tell, 0);
            tell = -1;
            continue;
        }
        int want = g_want.exchange(-1);
        if (want >= 0) {
            if (!SetMonitors(want)) {
                OpenMonitors();
                SetMonitors(want);
            }
            tell = want;
        }
        if (g_read.exchange(false) && want < 0 && GetTickCount64() - g_touched > 1500) {
            int now = OpenMonitors();
            if (GetTickCount64() - g_touched > 1500) Show(now);
        }
    }
    CloseMonitors();
    return 0;
}

// ---------------------------------------------------------------- the row
struct Row {
    wuxc::Grid parent{nullptr}, grid{nullptr};
    wux::FrameworkElement sliders{nullptr};
    wuxc::Slider slider{nullptr};
    wuxc::TextBlock text{nullptr};
    wux::Thickness margin{};
    winrt::event_token changed{}, wheel{}, entered{};
};
[[clang::no_destroy]] static Row g_row;
[[clang::no_destroy]] static winrt::Windows::UI::Core::CoreDispatcher g_dispatcher{nullptr};
static bool g_showing;  // The slider is moved by the mod, not by the user.

static void Refresh() {
    g_read = true;
    SetEvent(g_wake);
}

static void RemoveRow() {
    Row r = std::exchange(g_row, Row{});
    g_there = g_seen = false;
    if (!r.grid) return;
    r.parent.PointerEntered(r.entered);
    r.slider.ValueChanged(r.changed);
    r.grid.PointerWheelChanged(r.wheel);
    uint32_t at;
    if (r.parent.Children().IndexOf(r.grid, at)) r.parent.Children().RemoveAt(at);
    r.sliders.Margin(r.margin);
}

static void AddRow(wux::FrameworkElement const& sliders) {
    if (g_unloading || g_row.sliders == sliders) return;
    auto parent = wuxm::VisualTreeHelper::GetParent(sliders).try_as<wuxc::Grid>();
    if (!parent || parent.Name() != L"L1Grid") return;
    RemoveRow();
    Row r;
    r.parent = parent;
    r.sliders = sliders;
    r.margin = sliders.Margin();
    // The same places as in the volume's row: icon 40, slider 244, button 40.
    r.grid = wuxc::Grid();
    r.grid.Height(40);
    r.grid.Margin({12, 18, 14, 0});
    r.grid.VerticalAlignment(wux::VerticalAlignment::Top);
    r.grid.Background(wuxm::SolidColorBrush(winrt::Windows::UI::Color{0, 0, 0, 0}));  // For the wheel.
    r.grid.Visibility(wux::Visibility::Collapsed);  // Until a monitor answers.
    for (double w : {40.0, 0.0, 40.0}) {
        wuxc::ColumnDefinition c;
        c.Width(w ? wux::GridLength{w, wux::GridUnitType::Pixel} : wux::GridLength{1, wux::GridUnitType::Star});
        r.grid.ColumnDefinitions().Append(c);
    }
    wuxc::FontIcon icon;
    icon.FontFamily(wuxm::FontFamily(L"Segoe Fluent Icons"));
    icon.Glyph(L"\uE706");
    icon.FontSize(16);
    r.slider = wuxc::Slider();
    r.slider.Minimum(0);
    r.slider.Maximum(100);
    r.slider.Margin({4, 3, 4, -3});
    r.slider.Height(40);
    r.slider.IsThumbToolTipEnabled(false);
    wux::Automation::AutomationProperties::SetName(r.slider, L"Яркость");
    wuxc::Grid::SetColumn(r.slider, 1);
    r.text = wuxc::TextBlock();
    r.text.FontSize(14);
    r.text.HorizontalAlignment(wux::HorizontalAlignment::Center);
    r.text.VerticalAlignment(wux::VerticalAlignment::Center);
    wuxc::Grid::SetColumn(r.text, 2);
    r.grid.Children().Append(icon);
    r.grid.Children().Append(r.slider);
    r.grid.Children().Append(r.text);
    r.changed = r.slider.ValueChanged([](auto&&, wuxc::Primitives::RangeBaseValueChangedEventArgs const& e) {
        int v = (int)std::lround(e.NewValue());
        if (g_row.text) g_row.text.Text(winrt::to_hstring(v));
        if (g_showing) return;
        g_touched = GetTickCount64();
        g_want = v;
        SetEvent(g_wake);
    });
    r.wheel = r.grid.PointerWheelChanged([](auto&&, wux::Input::PointerRoutedEventArgs const& e) {
        if (!g_row.slider) return;
        int d = e.GetCurrentPoint(g_row.grid).Properties().MouseWheelDelta();
        g_row.slider.Value(g_row.slider.Value() + (d > 0 ? 2 : -2));
        e.Handled(true);
    });
    // The mouse came to the panel: maybe the brightness was changed elsewhere.
    r.entered = parent.PointerEntered([](auto&&, auto&&) {
        static ULONGLONG last;
        if (GetTickCount64() - last < 3000) return;
        last = GetTickCount64();
        Refresh();
    });
    wuxc::Grid::SetRow(r.grid, wuxc::Grid::GetRow(sliders));
    wuxc::Grid::SetColumnSpan(r.grid, wuxc::Grid::GetColumnSpan(sliders));
    r.grid.Loaded([](auto&&, auto&&) { g_there = true; });
    r.grid.Unloaded([](auto&&, auto&&) { g_there = false; });
    parent.Children().Append(r.grid);
    g_dispatcher = sliders.Dispatcher();
    g_row = r;
    Refresh();
}

static void Show(int percent) {
    auto d = g_dispatcher;
    if (!d || g_unloading) return;
    d.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [percent] {
        if (!g_row.grid || g_unloading) return;
        if (percent < 0) return;  // No answer: everything stays as it was.
        g_showing = true;
        g_row.slider.Value(percent);
        g_row.text.Text(winrt::to_hstring(percent));
        g_showing = false;
        if (g_row.grid.Visibility() == wux::Visibility::Collapsed) {
            auto m = g_row.margin;
            m.Top += kStep;
            g_row.sliders.Margin(m);
            g_row.grid.Visibility(wux::Visibility::Visible);
            g_seen = true;
        }
    });
}

static void OnSliders(wux::FrameworkElement const& s) {
    if (wuxm::VisualTreeHelper::GetParent(s)) {
        AddRow(s);
        return;
    }
    // Not in the window yet.
    auto token = std::make_shared<winrt::event_token>();
    *token = s.Loaded([token](winrt::Windows::Foundation::IInspectable const& o, auto&&) {
        auto f = o.as<wux::FrameworkElement>();
        f.Loaded(*token);
        try {
            AddRow(f);
        } catch (...) {
            Wh_Log(L"Error %08X", (int)winrt::to_hresult());
        }
    });
}

// ---------------------------------------------------------------- injection
static HANDLE g_stop, g_thread;
static winrt::com_ptr<IVisualTreeService3> g_tree;
static winrt::com_ptr<IVisualTreeServiceCallback2> g_watcher;

struct Watcher : winrt::implements<Watcher, IVisualTreeServiceCallback2, winrt::non_agile> {
    winrt::com_ptr<IXamlDiagnostics> diag;
    HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation, VisualElement e, VisualMutationType type) override try {
        if (type != Add || g_unloading || !e.Name || wcscmp(e.Name, L"SlidersGroup")) return S_OK;
        winrt::Windows::Foundation::IInspectable o;
        if (FAILED(diag->GetIInspectableFromHandle(e.Handle, reinterpret_cast<::IInspectable**>(winrt::put_abi(o))))) return S_OK;
        if (auto f = o.try_as<wux::FrameworkElement>()) OnSliders(f);
        return S_OK;
    } catch (...) {
        Wh_Log(L"Error %08X", (int)winrt::to_hresult());
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnElementStateChanged(InstanceHandle, VisualElementState, LPCWSTR) noexcept override { return S_OK; }
};

static HMODULE Self() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&Self, &m);
    return m;
}

static DWORD WINAPI Advise(LPVOID p) {
    winrt::com_ptr<IXamlDiagnostics> diag;
    diag.attach((IXamlDiagnostics*)p);
    if (auto tree = diag.try_as<IVisualTreeService3>()) {
        auto w = winrt::make_self<Watcher>();
        w->diag = diag;
        if (g_unloading) return 0;
        if (g_tree) g_tree->UnadviseVisualTreeChange(g_watcher.get());  // A second try.
        g_tree = tree;
        g_watcher = w.as<IVisualTreeServiceCallback2>();
        HRESULT hr = tree->AdviseVisualTreeChange(w.get());
        Wh_Log(L"Advise: %08X", hr);
    }
    return 0;
}

// {0D3B0B0F-6B43-4D0C-8F0B-2A8E3B8C5D17}
static constexpr CLSID kTap = {0x0d3b0b0f, 0x6b43, 0x4d0c, {0x8f, 0x0b, 0x2a, 0x8e, 0x3b, 0x8c, 0x5d, 0x17}};

static HANDLE g_site;  // XAML has accepted the mod.

struct Tap : winrt::implements<Tap, IObjectWithSite, winrt::non_agile> {
    winrt::com_ptr<IUnknown> site;
    HRESULT STDMETHODCALLTYPE SetSite(IUnknown* s) override {
        site.copy_from(s);
        if (site) {
            SetEvent(g_site);
            FreeLibrary(Self());  // Taken by InitializeXamlDiagnosticsEx.
            if (auto d = site.try_as<IXamlDiagnostics>()) {
                // Advising on this thread hangs.
                HANDLE t = CreateThread(nullptr, 0, Advise, d.detach(), 0, nullptr);
                if (t) CloseHandle(t);
            }
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSite(REFIID riid, void** out) noexcept override { return site.as(riid, out); }
};

struct Factory : winrt::implements<Factory, IClassFactory, winrt::non_agile> {
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer, REFIID riid, void** out) override {
        *out = nullptr;
        if (outer) return CLASS_E_NOAGGREGATION;
        return winrt::make<Tap>().as(riid, out);
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL) noexcept override { return S_OK; }
};

#pragma clang diagnostic ignored "-Wdll-attribute-on-redeclaration"
__declspec(dllexport) STDAPI DllGetClassObject(REFCLSID clsid, REFIID riid, LPVOID* out) {
    *out = nullptr;
    if (clsid != kTap) return CLASS_E_CLASSNOTAVAILABLE;
    return winrt::make<Factory>().as(riid, out);
}
__declspec(dllexport) STDAPI DllCanUnloadNow() { return winrt::get_module_lock() ? S_FALSE : S_OK; }

// Quick settings run in the window ControlCenterWindow; its XAML core has to exist.
static bool Join() {
    HMODULE xaml = GetModuleHandleW(L"Windows.UI.Xaml.dll");
    auto init = xaml ? (decltype(&InitializeXamlDiagnosticsEx))GetProcAddress(xaml, "InitializeXamlDiagnosticsEx") : nullptr;
    WCHAR path[MAX_PATH];
    if (!init || !GetModuleFileNameW(Self(), path, MAX_PATH)) return false;
    // XAML keeps only one request: the mods of this process take turns, otherwise they push each other out.
    WCHAR turnName[64];
    wsprintfW(turnName, L"Local\\SultanXamlTurn%u", GetCurrentProcessId());
    HANDLE turn = CreateMutexW(nullptr, FALSE, turnName);
    DWORD got = turn ? WaitForSingleObject(turn, 5000) : WAIT_FAILED;
    ResetEvent(g_site);
    HRESULT hr = E_FAIL;
    for (int i = 1; i <= 10000; i++) {
        WCHAR name[64];
        wsprintfW(name, L"VisualDiagConnection%d", i);
        hr = init(name, GetCurrentProcessId(), L"", path, kTap, nullptr);
        if (hr != HRESULT_FROM_WIN32(ERROR_NOT_FOUND)) break;
    }
    if (SUCCEEDED(hr)) WaitForSingleObject(g_site, 2000);
    if (got == WAIT_OBJECT_0 || got == WAIT_ABANDONED) ReleaseMutex(turn);
    if (turn) CloseHandle(turn);
    Wh_Log(L"Inject: %08X", hr);
    return SUCCEEDED(hr);
}

static HWND FindPanel() {
    HWND found = nullptr;
    EnumWindows([](HWND h, LPARAM p) -> BOOL {
        DWORD pid = 0;
        wchar_t name[64];
        GetWindowThreadProcessId(h, &pid);
        if (pid != GetCurrentProcessId() || !GetClassNameW(h, name, 64) || wcscmp(name, L"ControlCenterWindow")) return TRUE;
        *(HWND*)p = h;
        return FALSE;
    }, (LPARAM)&found);
    return found;
}

// True when the mod is unloaded. Ends early while the panel is open without the row.
static bool Pause(DWORD wait) {
    if (g_there) return WaitForSingleObject(g_stop, wait) != WAIT_TIMEOUT;
    for (DWORD t = 0; t < wait; t += 250) {
        if (WaitForSingleObject(g_stop, 250) != WAIT_TIMEOUT) return true;
        HWND panel = g_there || t < 500 ? nullptr : FindPanel();
        if (g_there || (panel && IsWindowVisible(panel))) return false;
    }
    return false;
}

// The panel's window gives no sign of opening, and at sign-in both joining it and asking the
// monitor can fail. So both are repeated, less and less often, until the row is there.
static DWORD WINAPI Watch(LPVOID) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    DWORD wait = 3000;
    do {
        if (g_there && g_seen) {
            wait = 3000;
            continue;
        }
        if (g_there) {
            g_read = true;
            SetEvent(g_wake);
        } else if (!FindPanel() || !Join()) {
            wait = 3000;
            continue;
        }
        wait = std::min<DWORD>(wait * 2, 60000);
    } while (!Pause(wait));
    CoUninitialize();
    return 0;
}

static HANDLE g_worker;

BOOL Wh_ModInit() {
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    g_site = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    return g_stop && g_wake && g_site;
}

void Wh_ModAfterInit() {
    g_worker = CreateThread(nullptr, 0, Work, g_stop, 0, nullptr);
    g_thread = CreateThread(nullptr, 0, Watch, nullptr, 0, nullptr);
}

void Wh_ModUninit() {
    g_unloading = true;
    SetEvent(g_stop);
    for (HANDLE t : {g_thread, g_worker}) {
        if (t) {
            WaitForSingleObject(t, INFINITE);
            CloseHandle(t);
        }
    }
    if (g_tree) g_tree->UnadviseVisualTreeChange(g_watcher.get());
    g_watcher = nullptr;
    g_tree = nullptr;
    if (g_dispatcher) {
        HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        g_dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::High, [done] {
            try {
                RemoveRow();
            } catch (...) {
            }
            SetEvent(done);
        });
        WaitForSingleObject(done, 5000);
        CloseHandle(done);
        g_dispatcher = nullptr;
    }
    CloseHandle(g_stop);
    CloseHandle(g_wake);
}
