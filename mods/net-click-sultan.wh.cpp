// ==WindhawkMod==
// @id              net-click-sultan
// @name            Internet Speed On Network Click [Sultan]
// @description     A click on the network icon opens the window of Sultan Net
// @version         1.3.3
// @author          Sultan
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lole32 -loleaut32 -lruntimeobject -luser32
// @license         GPL-3.0
// ==/WindhawkMod==

// Copyright (C) 2026 Sultan. GNU General Public License v3.0, see LICENSE.

// ==WindhawkModReadme==
/*
# Internet Speed On Network Click [Sultan]

A left click on the network icon of the taskbar opens Sultan Net. The volume icon beside it
opens the quick settings as before. Each of the two has its own highlight. While Sultan Net is not running,
a click works as before. The program is in the folder tools/sultan-net of the repository.
*/
// ==/WindhawkModReadme==

// Access to the taskbar's elements follows the TAP code of m417z's stylers
// (GNU GPL v3), which comes from TranslucentTB.

#include <windhawk_api.h>
#include <windows.h>
#undef GetCurrentTime
#include <initguid.h>
#include <ocidl.h>
#include <xamlom.h>
#include <algorithm>
#include <atomic>
#include <memory>
#include <utility>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.UI.Xaml.Automation.h>
#include <winrt/Windows.UI.Xaml.Automation.Peers.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Controls.Primitives.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.h>

namespace wux = winrt::Windows::UI::Xaml;
namespace wuxc = wux::Controls;
namespace wuxm = wux::Media;

static std::atomic<bool> g_unloading, g_found;
[[clang::no_destroy]] static wux::FrameworkElement g_button{nullptr};
[[clang::no_destroy]] static wux::UIElement g_root{nullptr};
[[clang::no_destroy]] static winrt::Windows::UI::Core::CoreDispatcher g_dispatcher{nullptr};
[[clang::no_destroy]] static winrt::Windows::Foundation::IInspectable g_down{nullptr}, g_up{nullptr}, g_tap{nullptr};
[[clang::no_destroy]] static wux::FrameworkElement g_frame{nullptr};
static winrt::event_token g_token;
static bool g_pressed;

static wux::FrameworkElement Find(wux::DependencyObject const& d, std::wstring_view type, std::wstring_view name, int depth = 0) {
    int n = depth > 25 ? 0 : wuxm::VisualTreeHelper::GetChildrenCount(d);
    for (int i = 0; i < n; i++) {
        auto c = wuxm::VisualTreeHelper::GetChild(d, i);
        auto f = c.try_as<wux::FrameworkElement>();
        if (f && (type.empty() || winrt::get_class_name(f) == type) && (name.empty() || f.Name() == name)) return f;
        if (auto r = Find(c, type, name, depth + 1)) return r;
    }
    return nullptr;
}

static HWND Panel() { return FindWindowW(nullptr, L"SultanNetPanel"); }

static void Detach() {
    if (g_root) {
        g_root.RemoveHandler(wux::UIElement::PointerPressedEvent(), g_down);
        g_root.RemoveHandler(wux::UIElement::PointerReleasedEvent(), g_up);
        g_root.RemoveHandler(wux::UIElement::TappedEvent(), g_tap);
    }
    g_root = nullptr;
    g_button = nullptr;
    g_pressed = false;
}

// While Explorer starts, the button comes later than the tray and may be made anew.
static void Attach() {
    if (g_unloading || !g_frame) return;
    auto button = Find(g_frame, L"SystemTray.OmniButton", L"ControlCenterButton");
    if (!button || !wuxm::VisualTreeHelper::GetChildrenCount(button)) return;
    // Network is the first icon of the button, volume and battery follow. The icon opens Windows' panel
    // by itself, so the clicks are taken from the part inside it, which gets them first.
    auto icon = Find(button, L"SystemTray.IconView", L"");
    if (!icon || !wuxm::VisualTreeHelper::GetChildrenCount(icon)) return;
    auto root = wuxm::VisualTreeHelper::GetChild(icon, 0).try_as<wux::UIElement>();
    if (!root || (root == g_root && button == g_button)) return;
    Detach();
    g_button = button;
    g_root = root;
    g_root.AddHandler(wux::UIElement::PointerPressedEvent(), g_down, true);
    g_root.AddHandler(wux::UIElement::PointerReleasedEvent(), g_up, true);
    g_root.AddHandler(wux::UIElement::TappedEvent(), g_tap, true);
    Wh_Log(L"Attached");
}

// ---------------------------------------------------------------- a highlight for every icon
struct Cell {
    wux::FrameworkElement item{nullptr};
    wux::Thickness margin{};
    wuxc::Border box{nullptr};
};
[[clang::no_destroy]] static std::vector<Cell> g_cells;
[[clang::no_destroy]] static wux::FrameworkElement g_owner{nullptr};
[[clang::no_destroy]] static wuxc::Panel g_grid{nullptr};
[[clang::no_destroy]] static wuxc::Border g_back{nullptr};  // Windows' highlight for all of them together.
[[clang::no_destroy]] static winrt::Windows::Foundation::IInspectable g_move{nullptr}, g_leave{nullptr};
static int64_t g_backToken, g_edgeToken;
static int g_over = -1;

static int g_open = -1;  // The icon whose window is open: 0 Sultan Net, 1 the quick settings.
[[clang::no_destroy]] static wux::DispatcherTimer g_timer{nullptr};
[[clang::no_destroy]] static wuxm::Brush g_fill{nullptr}, g_edge{nullptr};  // For an open window without the mouse.

// The icon of the open window stays marked; the icon under the mouse is marked too.
static void Paint() {
    if (!g_back) return;
    if (!g_fill) {
        g_fill = wuxm::SolidColorBrush(winrt::Windows::UI::Color{0x18, 255, 255, 255});
        g_edge = wuxm::SolidColorBrush(winrt::Windows::UI::Color{0x14, 255, 255, 255});
    }
    int last = (int)g_cells.size() - 1;
    for (int i = 0; i <= last; i++) {
        auto& b = g_cells[i].box;
        bool over = i == g_over, open = g_open >= 0 && i == std::min(g_open, last);
        wuxm::Brush fill = over ? g_back.Background() : open ? g_fill : nullptr;
        wuxm::Brush edge = over ? g_back.BorderBrush() : open ? g_edge : nullptr;
        if (b.Background() != fill) b.Background(fill);
        if (b.BorderBrush() != edge) b.BorderBrush(edge);
    }
}

// Neither window tells reliably when it opens and closes, so its visibility is looked up.
static void Look() {
    if (g_unloading || g_cells.empty()) return;
    static HWND quick, net;
    if (!IsWindow(quick)) quick = FindWindowW(L"ControlCenterWindow", nullptr);
    if (!IsWindow(net)) net = Panel();
    int open = net && IsWindowVisible(net) ? 0 : quick && IsWindowVisible(quick) ? 1 : -1;
    int over = g_over;
    if (over >= 0) {
        // The taskbar misses that the mouse left when a window opens under it.
        POINT p;
        wchar_t name[64] = L"";
        if (GetCursorPos(&p)) GetClassNameW(GetAncestor(WindowFromPoint(p), GA_ROOT), name, 64);
        if (wcscmp(name, L"Shell_TrayWnd")) over = -1;
    }
    if (open == g_open && over == g_over) return;
    g_open = open;
    g_over = over;
    Paint();
}

static void ClearCells() {
    if (g_owner) {
        for (auto e : {wux::UIElement::PointerEnteredEvent(), wux::UIElement::PointerMovedEvent()}) g_owner.RemoveHandler(e, g_move);
        for (auto e : {wux::UIElement::PointerExitedEvent(), wux::UIElement::PointerCanceledEvent()}) g_owner.RemoveHandler(e, g_leave);
    }
    if (g_back) {
        g_back.UnregisterPropertyChangedCallback(wuxc::Border::BackgroundProperty(), g_backToken);
        g_back.UnregisterPropertyChangedCallback(wuxc::Border::BorderBrushProperty(), g_edgeToken);
        g_back.ClearValue(wux::UIElement::OpacityProperty());
    }
    for (auto& c : g_cells) {
        c.item.Margin(c.margin);
        uint32_t at;
        if (g_grid && g_grid.Children().IndexOf(c.box, at)) g_grid.Children().RemoveAt(at);
    }
    g_cells.clear();
    g_owner = nullptr;
    g_grid = nullptr;
    g_back = nullptr;
    g_over = -1;
}

static void Split() {
    if (g_unloading || !g_frame) return;
    auto button = Find(g_frame, L"SystemTray.OmniButton", L"ControlCenterButton");
    if (!button || !wuxm::VisualTreeHelper::GetChildrenCount(button)) return;
    auto grid = wuxm::VisualTreeHelper::GetChild(button, 0).try_as<wuxc::Panel>();
    auto icons = Find(button, L"Windows.UI.Xaml.Controls.StackPanel", L"").try_as<wuxc::Panel>();
    auto back = Find(button, L"Windows.UI.Xaml.Controls.Border", L"BackgroundBorder").try_as<wuxc::Border>();
    if (!grid || !icons || !back) return;
    std::vector<wux::FrameworkElement> items;
    for (auto const& c : icons.Children()) {
        auto f = c.try_as<wux::FrameworkElement>();
        if (f && f.ActualWidth() > 0) items.push_back(f);
    }
    if (items.empty()) return;
    bool same = grid == g_grid && items.size() == g_cells.size();
    for (size_t i = 0; same && i < items.size(); i++) same = items[i] == g_cells[i].item;
    if (!same) {
        ClearCells();
        g_owner = button;
        g_grid = grid;
        g_back = back;
        uint32_t at = 0;
        grid.Children().IndexOf(back, at);
        for (size_t i = 0; i < items.size(); i++) {
            Cell c{items[i], items[i].Margin(), wuxc::Border()};
            // Every icon gets as much room as an icon of its own, like the bin.
            auto m = c.margin;
            if (i + 1 < items.size()) m.Right += 4;
            c.item.Margin(m);
            c.box.IsHitTestVisible(false);
            c.box.HorizontalAlignment(wux::HorizontalAlignment::Left);
            c.box.CornerRadius(back.CornerRadius());
            c.box.BorderThickness(back.BorderThickness());
            c.box.BackgroundSizing(back.BackgroundSizing());
            g_cells.push_back(c);
            grid.Children().InsertAt(at + 1 + (uint32_t)i, c.box);
        }
        back.Opacity(0);
        g_backToken = back.RegisterPropertyChangedCallback(wuxc::Border::BackgroundProperty(), [](auto&&, auto&&) { Paint(); });
        g_edgeToken = back.RegisterPropertyChangedCallback(wuxc::Border::BorderBrushProperty(), [](auto&&, auto&&) { Paint(); });
        for (auto e : {wux::UIElement::PointerEnteredEvent(), wux::UIElement::PointerMovedEvent()}) button.AddHandler(e, g_move, true);
        for (auto e : {wux::UIElement::PointerExitedEvent(), wux::UIElement::PointerCanceledEvent()}) button.AddHandler(e, g_leave, true);
        Wh_Log(L"Split into %d", (int)items.size());
    }
    for (auto& c : g_cells) {
        double x = c.item.TransformToVisual(g_grid).TransformPoint({0, 0}).X - 4, w = c.item.ActualWidth() + 8;
        auto m = g_back.Margin();
        // Set only when it changed: this runs after every layout.
        if (c.box.Width() != w) c.box.Width(w);
        auto o = c.box.Margin();
        if (o.Left != x || o.Top != m.Top || o.Bottom != m.Bottom) c.box.Margin({x, m.Top, 0, m.Bottom});
    }
    Paint();
}

static void SafeAttach() {
    try {
        Attach();
        Split();
    } catch (...) {
        Wh_Log(L"Error %08X", (int)winrt::to_hresult());
    }
}

static void OnTray(wux::FrameworkElement const& frame) {
    if (g_found.exchange(true)) return;
    g_frame = frame;
    g_dispatcher = frame.Dispatcher();
    g_down = winrt::box_value(wux::Input::PointerEventHandler([](auto&&, wux::Input::PointerRoutedEventArgs const& e) {
        try {
            auto p = e.GetCurrentPoint(g_button);
            g_pressed = !g_unloading && !p.Properties().IsRightButtonPressed() && !p.Properties().IsMiddleButtonPressed() && Panel();
            if (g_pressed) e.Handled(true);
        } catch (...) { g_pressed = false; }
    }));
    g_up = winrt::box_value(wux::Input::PointerEventHandler([](auto&&, wux::Input::PointerRoutedEventArgs const& e) {
        if (!g_pressed) return;
        g_pressed = false;
        e.Handled(true);
        HWND w = Panel();
        if (!w) return;
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        AllowSetForegroundWindow(pid);
        PostMessageW(w, RegisterWindowMessageW(L"SultanNetToggle"), 0, 0);
    }));
    g_tap = winrt::box_value(wux::Input::TappedEventHandler([](auto&&, wux::Input::TappedRoutedEventArgs const& e) {
        try {
            if (!g_unloading && Panel()) e.Handled(true);
        } catch (...) {
        }
    }));
    g_move = winrt::box_value(wux::Input::PointerEventHandler([](auto&&, wux::Input::PointerRoutedEventArgs const& e) {
        try {
            if (g_unloading || !g_grid) return;
            double x = e.GetCurrentPoint(g_grid).Position().X;
            int over = -1;
            for (int i = 0; i < (int)g_cells.size(); i++) {
                if (x >= g_cells[i].box.Margin().Left) over = i;
            }
            if (over < 0) over = 0;
            if (over != g_over) {
                g_over = over;
                Paint();
            }
        } catch (...) {
        }
    }));
    g_leave = winrt::box_value(wux::Input::PointerEventHandler([](auto&&, auto&&) {
        g_over = -1;
        try {
            Paint();
        } catch (...) {
        }
    }));
    g_timer = wux::DispatcherTimer();
    g_timer.Interval(std::chrono::milliseconds(150));
    g_timer.Tick([](auto&&, auto&&) {
        try {
            Look();
        } catch (...) {
        }
    });
    g_timer.Start();
    // Comes after every change of the taskbar, and with the clock.
    g_token = frame.LayoutUpdated([](auto&&, auto&&) { SafeAttach(); });
    SafeAttach();
}

static void Restore() {
    if (g_timer) g_timer.Stop();
    g_timer = nullptr;
    if (g_frame) g_frame.LayoutUpdated(g_token);
    Detach();
    ClearCells();
    g_down = g_up = g_tap = g_move = g_leave = nullptr;
    g_fill = g_edge = nullptr;
    g_frame = nullptr;
}

// ---------------------------------------------------------------- injection
static HANDLE g_stop, g_thread;

struct Watcher : winrt::implements<Watcher, IVisualTreeServiceCallback2, winrt::non_agile> {
    winrt::com_ptr<IXamlDiagnostics> diag;
    HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation, VisualElement e, VisualMutationType type) override try {
        if (type != Add || g_unloading || g_found || !e.Name || wcscmp(e.Name, L"SystemTrayFrameGrid")) return S_OK;
        winrt::Windows::Foundation::IInspectable o;
        if (FAILED(diag->GetIInspectableFromHandle(e.Handle, reinterpret_cast<::IInspectable**>(winrt::put_abi(o))))) return S_OK;
        if (auto f = o.try_as<wux::FrameworkElement>()) OnTray(f);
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
        // Reports every element once. Afterwards the mod looks by itself.
        tree->AdviseVisualTreeChange(w.get());
        tree->UnadviseVisualTreeChange(w.get());
    }
    return 0;
}

// {B7C0D3E1-94A5-4F6E-A3D2-61F08C2E7B49}
static constexpr CLSID kTap = {0xb7c0d3e1, 0x94a5, 0x4f6e, {0xa3, 0xd2, 0x61, 0xf0, 0x8c, 0x2e, 0x7b, 0x49}};

struct Tap : winrt::implements<Tap, IObjectWithSite, winrt::non_agile> {
    winrt::com_ptr<IUnknown> site;
    HRESULT STDMETHODCALLTYPE SetSite(IUnknown* s) override {
        site.copy_from(s);
        if (site) {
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

// The taskbar appears some time after Explorer starts.
// True when there is nothing more to do.
static bool Wait() {
    for (int i = 0; i < 6; i++) {
        if (WaitForSingleObject(g_stop, 500) != WAIT_TIMEOUT || g_found) return true;
    }
    return false;
}

static DWORD WINAPI Watch(LPVOID) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    do {
        bool found = false;
        EnumWindows([](HWND h, LPARAM p) -> BOOL {
            DWORD pid = 0;
            wchar_t name[64];
            GetWindowThreadProcessId(h, &pid);
            if (pid == GetCurrentProcessId() && GetClassNameW(h, name, 64) && !wcscmp(name, L"Shell_TrayWnd")) *(bool*)p = true;
            return TRUE;
        }, (LPARAM)&found);
        if (!found) continue;
        HMODULE xaml = GetModuleHandleW(L"Windows.UI.Xaml.dll");
        auto init = xaml ? (decltype(&InitializeXamlDiagnosticsEx))GetProcAddress(xaml, "InitializeXamlDiagnosticsEx") : nullptr;
        WCHAR path[MAX_PATH];
        if (!init || !GetModuleFileNameW(Self(), path, MAX_PATH)) continue;
        HRESULT hr = E_FAIL;
        for (int i = 1; i <= 10000; i++) {
            WCHAR name[64];
            wsprintfW(name, L"VisualDiagConnection%d", i);
            hr = init(name, GetCurrentProcessId(), L"", path, kTap, nullptr);
            if (hr != HRESULT_FROM_WIN32(ERROR_NOT_FOUND)) break;
        }
        Wh_Log(L"Inject: %08X", hr);
    } while (!Wait());
    CoUninitialize();
    return 0;
}


BOOL Wh_ModInit() {
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    return g_stop != nullptr;
}

void Wh_ModAfterInit() {
    g_thread = CreateThread(nullptr, 0, Watch, nullptr, 0, nullptr);
}

void Wh_ModUninit() {
    g_unloading = true;
    SetEvent(g_stop);
    if (g_thread) {
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
    if (g_dispatcher) {
        HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        g_dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::High, [done] {
            try {
                Restore();
            } catch (...) {
            }
            SetEvent(done);
        });
        WaitForSingleObject(done, 5000);
        CloseHandle(done);
        g_dispatcher = nullptr;
    }
    CloseHandle(g_stop);
}
