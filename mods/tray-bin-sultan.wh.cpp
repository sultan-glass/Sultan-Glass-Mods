// ==WindhawkMod==
// @id              tray-bin-sultan
// @name            Tray Bin Beside Network [Sultan]
// @description     Puts the MiniBin tray icon right before the network icon
// @version         1.1.0
// @author          Sultan
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lole32 -loleaut32 -lruntimeobject -luser32
// @license         GPL-3.0
// ==/WindhawkMod==

// Copyright (C) 2026 Sultan. GNU General Public License v3.0, see LICENSE.
// Parts follow the code of m417z's Windhawk mods and TranslucentTB (both GPL-3.0).

// ==WindhawkModReadme==
/*
# Tray Bin Beside Network [Sultan]

Moves the tray icon of MiniBin to the right, past the language, next to the network
icon. The other icons close the gap.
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

[[clang::no_destroy]] static wuxc::Panel g_frame{nullptr};
[[clang::no_destroy]] static winrt::Windows::UI::Core::CoreDispatcher g_dispatcher{nullptr};
[[clang::no_destroy]] static std::vector<winrt::weak_ref<wux::UIElement>> g_moved;
// The picture that is replaced by the sign of Windows' own icon font.
[[clang::no_destroy]] static winrt::weak_ref<wux::UIElement> g_image;
[[clang::no_destroy]] static wuxc::Grid g_sign{nullptr};
static winrt::event_token g_token;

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

static void Move(wux::UIElement const& e, double x) {
    auto t = e.RenderTransform().try_as<wuxm::TranslateTransform>();
    if (t && t.X() == x) return;
    bool known = false;
    for (auto& w : g_moved) known |= w.get() == e;
    if (!known) {
        if (!x) return;
        std::erase_if(g_moved, [](auto& w) { return !w.get(); });
        g_moved.push_back(winrt::make_weak(e));
    }
    if (x) {
        wuxm::TranslateTransform n;
        n.X(x);
        e.RenderTransform(n);
    } else {
        e.ClearValue(wux::UIElement::RenderTransformProperty());
    }
}

static void RemoveSign() {
    if (g_sign) {
        if (auto p = wuxm::VisualTreeHelper::GetParent(g_sign).try_as<wuxc::Panel>()) {
            uint32_t at;
            if (p.Children().IndexOf(g_sign, at)) p.Children().RemoveAt(at);
        }
        g_sign = nullptr;
    }
    if (auto i = g_image.get()) i.ClearValue(wux::UIElement::OpacityProperty());
    g_image = nullptr;
}

// How high the rubbish stands, like in MiniBin's own pictures: 0 to 4 quarters.
static int Level(std::wstring_view size) {
    std::wstring s(size);
    for (auto& c : s) if (c == L',') c = L'.';
    wchar_t* end = nullptr;
    double mb = wcstod(s.c_str(), &end);
    if (mb <= 0) return 0;
    while (*end == L' ' || *end == 0xA0 || *end == 0x202F) end++;
    switch (*end) {
        case L'Т': case L'T': mb *= 1024 * 1024; break;
        case L'Г': case L'G': mb *= 1024; break;
        case L'М': case L'M': break;
        case L'К': case L'K': mb /= 1024; break;
        default: mb /= 1024 * 1024;
    }
    // MaxFillSizeMB in minibin.ini
    static const UINT full = std::max(1u, GetPrivateProfileIntW(L"History", L"MaxFillSizeMB", 80960, L"C:\\Program Files (x86)\\MiniBin\\minibin.ini"));
    return std::clamp((int)std::ceil(mb / full * 4), 1, 4);
}

static void SetSign(wux::FrameworkElement const& view, int level) {
    auto image = Find(view, L"Windows.UI.Xaml.Controls.Image", L"");
    if (!image) return;
    if (g_image.get() != image || !g_sign || !wuxm::VisualTreeHelper::GetParent(g_sign)) {
        RemoveSign();
        auto box = wuxm::VisualTreeHelper::GetParent(image).try_as<wuxc::Panel>();
        if (!box) return;
        wuxc::Grid sign;
        sign.IsHitTestVisible(false);
        sign.HorizontalAlignment(wux::HorizontalAlignment::Center);
        sign.VerticalAlignment(wux::VerticalAlignment::Center);
        wuxc::Border fill;  // The rubbish.
        fill.Width(8);
        fill.VerticalAlignment(wux::VerticalAlignment::Bottom);
        fill.Margin({0, 0, 0, 1});
        fill.Background(wuxm::SolidColorBrush(winrt::Windows::UI::Color{255, 0x22, 0xD8, 0x5E}));
        wuxc::TextBlock text;
        text.FontFamily(wuxm::FontFamily(L"Segoe Fluent Icons"));
        text.FontSize(16);
        text.Text(L"\uE74D");
        sign.Children().Append(fill);
        sign.Children().Append(text);
        box.Children().Append(sign);
        g_sign = sign;
        g_image = winrt::make_weak(image.as<wux::UIElement>());
    }
    if (image.Opacity() != 0) image.Opacity(0);
    auto fill = g_sign.Children().GetAt(0).as<wuxc::Border>();
    auto text = g_sign.Children().GetAt(1).as<wuxc::TextBlock>();
    // The color of the network sign, in the light and the dark theme.
    if (auto net = Find(g_frame, L"SystemTray.OmniButton", L"ControlCenterButton")) {
        if (auto base = Find(net, L"SystemTray.AdaptiveTextBlock", L"Base")) {
            if (auto t = Find(base, L"Windows.UI.Xaml.Controls.TextBlock", L"").try_as<wuxc::TextBlock>()) {
                if (text.Foreground() != t.Foreground()) text.Foreground(t.Foreground());
            }
        }
    }
    static const double heights[] = {0, 4, 6, 8, 10};
    if (fill.Height() != heights[level]) fill.Height(heights[level]);
    auto v = level ? wux::Visibility::Visible : wux::Visibility::Collapsed;
    if (fill.Visibility() != v) fill.Visibility(v);
}

static void Arrange() {
    // The icons, then everything up to the button of network and volume.
    wuxc::Panel icons{nullptr};
    std::vector<wux::FrameworkElement> between;
    for (auto const& c : g_frame.Children()) {
        auto f = c.try_as<wux::FrameworkElement>();
        if (!f) continue;
        auto name = f.Name();
        if (name == L"NotificationAreaIcons") {
            icons = Find(f, L"Windows.UI.Xaml.Controls.StackPanel", L"").try_as<wuxc::Panel>();
        } else if (name == L"ControlCenterButton") {
            break;
        } else if (icons) {
            between.push_back(f);
        }
    }
    if (!icons) return;
    std::vector<wux::FrameworkElement> items;
    wux::FrameworkElement bin{nullptr};
    winrt::hstring tip;
    size_t at = 0;
    for (auto const& c : icons.Children()) {
        auto f = c.try_as<wux::FrameworkElement>();
        if (!f) continue;
        if (!bin && wuxm::VisualTreeHelper::GetChildrenCount(f)) {
            if (auto view = wuxm::VisualTreeHelper::GetChild(f, 0).try_as<wux::FrameworkElement>()) {
                auto name = wux::Automation::AutomationProperties::GetName(view);
                if (std::wstring_view(name).starts_with(L"MiniBin")) {
                    bin = f;
                    // The name keeps the first size, the tooltip after it has the present one.
                    if (auto peer = wux::Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(view)) tip = peer.GetName();
                    at = items.size();
                }
            }
        }
        items.push_back(f);
    }
    double step = bin ? bin.ActualWidth() : 0, way = 0;
    for (size_t i = 0; i < items.size(); i++) {
        bool after = bin && i > at;
        if (after) way += items[i].ActualWidth();
        if (items[i] != bin) Move(items[i], after ? -step : 0);
    }
    for (auto& f : between) {
        way += f.ActualWidth();
        Move(f, -step);
    }
    if (!bin) {
        RemoveSign();
        return;
    }
    Move(bin, way);
    std::wstring_view t = tip;
    while (!t.empty() && (t.back() == L'\n' || t.back() == L'\r' || t.back() == L' ')) t.remove_suffix(1);
    size_t line = t.find_last_of(L"\r\n");
    SetSign(bin, line == t.npos ? 0 : Level(t.substr(line + 1)));
}

static void SafeArrange() {
    try {
        if (!g_unloading && g_frame) Arrange();
    } catch (...) {
        Wh_Log(L"Error %08X", (int)winrt::to_hresult());
    }
}

static void OnTray(wux::FrameworkElement const& f) {
    auto frame = f.try_as<wuxc::Panel>();
    if (!frame || g_found.exchange(true)) return;
    g_frame = frame;
    g_dispatcher = frame.Dispatcher();
    // Comes after every change of the taskbar, and with the clock.
    g_token = frame.LayoutUpdated([](auto&&, auto&&) { SafeArrange(); });
    SafeArrange();
}

static void Restore() {
    if (g_frame) g_frame.LayoutUpdated(g_token);
    for (auto& w : g_moved) {
        if (auto e = w.get()) e.ClearValue(wux::UIElement::RenderTransformProperty());
    }
    g_moved.clear();
    RemoveSign();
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

// {5D1E7A42-6B43-4D0C-8F0B-2A8E3B8C5D17}
static constexpr CLSID kTap = {0x5d1e7a42, 0x6b43, 0x4d0c, {0x8f, 0x0b, 0x2a, 0x8e, 0x3b, 0x8c, 0x5d, 0x17}};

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
