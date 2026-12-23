// ==WindhawkMod==
// @id              widgets-glass-sultan
// @name            Widgets Board Glass [Sultan]
// @description     Makes the Windows 11 widgets board see-through and as small as the weather card
// @version         1.3.2
// @author          Sultan
// @include         WidgetBoard.exe
// @architecture    x86-64
// @compilerOptions -lole32 -loleaut32 -lruntimeobject -ldwmapi -lcomctl32
// @license         GPL-3.0
// ==/WindhawkMod==

// Copyright (C) 2026 Sultan. GNU General Public License v3.0, see LICENSE.
// Parts follow the code of m417z's Windhawk mods and TranslucentTB (both GPL-3.0).

// Access to the window's elements follows the TAP code of m417z's stylers
// (GNU GPL v3), which comes from TranslucentTB.

#include <windhawk_utils.h>
#undef GetCurrentTime
#include <initguid.h>
#include <ocidl.h>
#include <roapi.h>
#include <xamlom.h>
#include <algorithm>
#include <atomic>
#include <commctrl.h>
#include <string>
#include <vector>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.UI.Composition.h>
#include <winrt/Microsoft.UI.h>
#include <winrt/Microsoft.UI.Composition.h>
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <dwmapi.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Microsoft.UI.Xaml.h>

namespace mux = winrt::Microsoft::UI::Xaml;
namespace muxc = winrt::Microsoft::UI::Xaml::Controls;
namespace muxm = winrt::Microsoft::UI::Xaml::Media;
namespace mud = winrt::Microsoft::UI::Dispatching;

static std::atomic<bool> g_found;
static std::atomic<bool> g_unloading;
static HANDLE g_stop, g_thread;
[[clang::no_destroy]] static mud::DispatcherQueue g_queue{nullptr};
[[clang::no_destroy]] static mud::DispatcherQueueTimer g_timer{nullptr};
[[clang::no_destroy]] static std::vector<winrt::weak_ref<mux::XamlRoot>> g_roots;

// What was changed, to put it back when the mod is turned off.
struct Saved {
    winrt::weak_ref<mux::DependencyObject> object;
    mux::DependencyProperty property{nullptr};
    winrt::Windows::Foundation::IInspectable value;
};
[[clang::no_destroy]] static std::vector<Saved> g_saved;

static void Clear(mux::FrameworkElement const& f, mux::DependencyProperty const& property) {
    auto brush = f.GetValue(property).try_as<muxm::SolidColorBrush>();
    if (!brush || brush.Color().A < 0x20) {
        return;
    }
    g_saved.push_back({winrt::make_weak(f.as<mux::DependencyObject>()), property,
                       f.ReadLocalValue(property)});
    f.SetValue(property, muxm::SolidColorBrush(winrt::Windows::UI::Color{0, 0, 0, 0}));
}

// Only the big layers: cards and buttons keep their own background.
static void Walk(mux::DependencyObject const& d, int depth) {
    if (auto f = d.try_as<mux::FrameworkElement>()) {
        if (f.ActualWidth() < 400 || f.ActualHeight() < 500) {
            return;
        }
        if (f.try_as<muxc::Panel>()) {
            Clear(f, muxc::Panel::BackgroundProperty());
        } else if (f.try_as<muxc::Border>()) {
            Clear(f, muxc::Border::BackgroundProperty());
        } else if (f.try_as<muxc::ContentPresenter>()) {
            Clear(f, muxc::ContentPresenter::BackgroundProperty());
        } else if (f.try_as<muxc::Control>()) {
            Clear(f, muxc::Control::BackgroundProperty());
        }
    }
    if (depth > 40) {
        return;
    }
    int n = muxm::VisualTreeHelper::GetChildrenCount(d);
    for (int i = 0; i < n; i++) {
        Walk(muxm::VisualTreeHelper::GetChild(d, i), depth + 1);
    }
}

// The board draws its thick acrylic as a separate visual on the element
// AcrylicAnchor. It is replaced by the blurred desktop with a light black tint.
namespace wuc = winrt::Windows::UI::Composition;
namespace muco = winrt::Microsoft::UI::Composition;
using Preview = mux::Hosting::ElementCompositionPreview;

// Microsoft.UI.Content.ContentExternalBackdropLink, missing in the headers.
struct __declspec(uuid("1054BF83-B35B-5FDE-8DD7-AC3BB3E6CE27")) ILink : ::IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_DispatcherQueue(void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExternalBackdropBorderMode(int*) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_ExternalBackdropBorderMode(int) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_PlacementVisual(void**) = 0;
};
struct __declspec(uuid("46CAC6FB-BB51-510A-958D-E0EB4160F678")) ILinkStatics : ::IInspectable {
    virtual HRESULT STDMETHODCALLTYPE Create(void* compositor, void** link) = 0;
};

__CRT_UUID_DECL(ILinkStatics, 0x46CAC6FB, 0xBB51, 0x510A, 0x95, 0x8D, 0xE0, 0xEB, 0x41, 0x60, 0xF6, 0x78)

struct Glass {
    winrt::weak_ref<mux::FrameworkElement> anchor;
    muco::Visual old{nullptr};
    muco::ContainerVisual mine{nullptr};
    muco::Visual placement{nullptr};
    muco::SpriteVisual tint{nullptr};
    muco::RectangleClip clip{nullptr};
    winrt::Windows::Foundation::IInspectable link{nullptr};
    wuc::Compositor system{nullptr};
};
[[clang::no_destroy]] static std::vector<Glass> g_glass;

static void SetGlass(mux::FrameworkElement const& anchor, HWND hwnd) {
    Glass* g = nullptr;
    for (auto& x : g_glass) {
        if (x.anchor.get() == anchor) g = &x;
    }
    auto now = Preview::GetElementChildVisual(anchor);
    if (!g) {
        if (!now) return;  // The acrylic isn't there yet.
        BOOL on = TRUE;
        DwmSetWindowAttribute(hwnd, 17 /* DWMWA_USE_HOSTBACKDROPBRUSH */, &on, sizeof(on));
        Glass n;
        n.anchor = winrt::make_weak(anchor);
        n.old = now;
        auto c = now.Compositor();
        n.system = wuc::Compositor();
        winrt::com_ptr<ILinkStatics> statics;
        winrt::hstring name = L"Microsoft.UI.Content.ContentExternalBackdropLink";
        winrt::check_hresult(RoGetActivationFactory((HSTRING)winrt::get_abi(name),
                                                    __uuidof(ILinkStatics), statics.put_void()));
        winrt::com_ptr<ILink> link;
        winrt::check_hresult(statics->Create(winrt::get_abi(c), link.put_void()));
        winrt::copy_from_abi(n.link, link.get());
        n.link.as<muco::ICompositionSupportsSystemBackdrop>().SystemBackdrop(
            n.system.CreateHostBackdropBrush());
        link->put_ExternalBackdropBorderMode((int)muco::CompositionBorderMode::Soft);
        winrt::check_hresult(link->get_PlacementVisual(winrt::put_abi(n.placement)));
        n.clip = c.CreateRectangleClip(0, 0, 0, 0, {8, 8}, {8, 8}, {8, 8}, {8, 8});
        n.placement.Clip(n.clip);
        n.tint = c.CreateSpriteVisual();
        n.tint.Brush(c.CreateColorBrush(winrt::Windows::UI::Color{0x1A, 0, 0, 0}));
        n.tint.Clip(n.clip);
        n.mine = c.CreateContainerVisual();
        n.mine.Children().InsertAtTop(n.placement);
        n.mine.Children().InsertAtTop(n.tint);
        g_glass.push_back(n);
        g = &g_glass.back();
    } else if (now && now != g->mine) {
        g->old = now;
    }
    float w = (float)anchor.ActualWidth(), h = (float)anchor.ActualHeight();
    g->placement.Size({w, h});
    g->tint.Size({w, h});
    g->clip.Right(w);
    g->clip.Bottom(h);
    if (now != g->mine) Preview::SetElementChildVisual(anchor, g->mine);
}

static mux::FrameworkElement FindAnchor(mux::DependencyObject const& d, int depth) {
    if (auto f = d.try_as<mux::FrameworkElement>()) {
        if (f.Name() == L"AcrylicAnchor") return f;
    }
    int n = depth > 40 ? 0 : muxm::VisualTreeHelper::GetChildrenCount(d);
    for (int i = 0; i < n; i++) {
        if (auto f = FindAnchor(muxm::VisualTreeHelper::GetChild(d, i), depth + 1)) return f;
    }
    return nullptr;
}

// The board becomes as small as its cards: no column at the left, no heading.
static HWND g_board;
static int g_bigW, g_bigH, g_w, g_h;  // In pixels; g_w is 0 until it's known.
static bool g_moving;

static LRESULT CALLBACK BoardProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                  DWORD_PTR) {
    if (msg == WM_WINDOWPOSCHANGING && !g_moving && !g_unloading && g_w) {
        auto p = (WINDOWPOS*)lParam;
        if (!(p->flags & SWP_NOSIZE) && p->cx > 0 && p->cy > 0) {
            if (p->cx != g_w || p->cy != g_h) {
                g_bigW = p->cx;
                g_bigH = p->cy;
            }
            p->cx = g_w;
            p->cy = std::min(g_h, g_bigH);
        }
        // Stays right above the taskbar.
        if (!(p->flags & SWP_NOMOVE)) {
            p->y += g_bigH - std::min(g_h, g_bigH);
        }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void Put(mux::DependencyObject const& o, mux::DependencyProperty const& property,
                winrt::Windows::Foundation::IInspectable const& value) {
    for (auto& x : g_saved) {
        if (x.property == property && x.object.get() == o) return;
    }
    g_saved.push_back({winrt::make_weak(o), property, o.ReadLocalValue(property)});
    o.SetValue(property, value);
}

struct Parts {
    muxc::NavigationView nav{nullptr};
    mux::FrameworkElement title{nullptr}, view{nullptr};
    std::vector<mux::FrameworkElement> cards;
};
static void Collect(mux::DependencyObject const& d, int depth, Parts& p) {
    if (auto f = d.try_as<mux::FrameworkElement>()) {
        auto name = f.Name();
        if (name == L"NavigationViewPanel") p.nav = f.try_as<muxc::NavigationView>();
        else if (name == L"WidgetBoardTitle") p.title = f;
        else if (name == L"WidgetBoardLayoutView") p.view = f;
        if (winrt::get_class_name(f) == L"WidgetBoard.WidgetFrame") {
            p.cards.push_back(f);
            return;
        }
    }
    int n = depth > 40 ? 0 : muxm::VisualTreeHelper::GetChildrenCount(d);
    for (int i = 0; i < n; i++) {
        Collect(muxm::VisualTreeHelper::GetChild(d, i), depth + 1, p);
    }
}

static void Shrink(mux::XamlRoot const& root, HWND hwnd) {
    Parts p;
    Collect(root.Content(), 0, p);
    if (!p.nav || !p.title || !p.view) return;
    float width = 0, bottom = 0;
    for (auto& c : p.cards) {
        if (c.ActualHeight() < 60) continue;
        auto at = c.TransformToVisual(p.view).TransformPoint({0, 0});
        width = std::max(width, (float)c.ActualWidth());
        bottom = std::max(bottom, at.Y + (float)c.ActualHeight());
    }
    if (!width) return;  // Still loading, or there are no cards.
    if (g_board != hwnd) {
        RECT rc;
        GetWindowRect(hwnd, &rc);
        if (!g_w) {
            g_bigW = rc.right - rc.left;
            g_bigH = rc.bottom - rc.top;
        }
        g_board = hwnd;
        WindhawkUtils::SetWindowSubclassFromAnyThread(hwnd, BoardProc, 0);
    }
    Put(p.nav, muxc::NavigationView::IsPaneVisibleProperty(), winrt::box_value(false));
    if (auto bar = muxm::VisualTreeHelper::GetParent(p.title)) {
        Put(bar, mux::UIElement::VisibilityProperty(), winrt::box_value(mux::Visibility::Collapsed));
    }
    Put(p.view, mux::FrameworkElement::MarginProperty(), winrt::box_value(mux::Thickness{3, 4, 0, 0}));
    // 17 is the shadow and the border at each side, 16 the space around a card.
    double scale = root.RasterizationScale();
    int w = (int)((width + 32 + 34) * scale + 0.5), h = (int)((bottom + 4 + 16 + 34) * scale + 0.5);
    h = std::min(h, g_bigH);
    if (w == g_w && h == g_h) return;
    RECT rc;
    GetWindowRect(hwnd, &rc);
    g_w = w;
    g_h = h;
    g_moving = true;
    SetWindowPos(hwnd, nullptr, rc.left, rc.bottom - h, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
    g_moving = false;
}

static void Tick() {
    for (auto& w : g_roots) {
        auto root = w.get();
        if (root && root.IsHostVisible() && root.Content()) {
            Walk(root.Content(), 0);
            if (auto anchor = FindAnchor(root.Content(), 0)) {
                HWND hwnd = (HWND)root.ContentIslandEnvironment().AppWindowId().Value;
                SetGlass(anchor, hwnd);
                Shrink(root, hwnd);
            }
        }
    }
}

static void Restore() {
    for (auto& s : g_saved) {
        if (auto o = s.object.get()) {
            if (s.value == mux::DependencyProperty::UnsetValue()) {
                o.ClearValue(s.property);
            } else {
                o.SetValue(s.property, s.value);
            }
        }
    }
    g_saved.clear();
    for (auto& g : g_glass) {
        if (auto anchor = g.anchor.get()) {
            Preview::SetElementChildVisual(anchor, g.old);
        }
        g.link.as<winrt::Windows::Foundation::IClosable>().Close();
    }
    g_glass.clear();
}

struct Watcher : winrt::implements<Watcher, IVisualTreeServiceCallback2, winrt::non_agile> {
    winrt::com_ptr<IXamlDiagnostics> diag;
    HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation, VisualElement e, VisualMutationType type) override try {
        if (type != Add) return S_OK;
        winrt::Windows::Foundation::IInspectable o;
        if (FAILED(diag->GetIInspectableFromHandle(e.Handle, reinterpret_cast<::IInspectable**>(winrt::put_abi(o))))) return S_OK;
        auto f = o.try_as<mux::UIElement>();
        if (!f) return S_OK;
        auto root = f.XamlRoot();
        if (!root) return S_OK;
        for (auto& w : g_roots) {
            if (w.get() == root) return S_OK;
        }
        g_roots.push_back(winrt::make_weak(root));
        g_found = true;
        if (!g_timer) {
            g_queue = mud::DispatcherQueue::GetForCurrentThread();
            g_timer = g_queue.CreateTimer();
            g_timer.Interval(std::chrono::milliseconds(300));
            g_timer.Tick([](auto&&, auto&&) {
                try {
                    if (!g_unloading) Tick();
                } catch (...) {
                    Wh_Log(L"Error %08X", (int)winrt::to_hresult());
                }
            });
            g_timer.Start();
        }
        return S_OK;
    } catch (...) {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnElementStateChanged(InstanceHandle, VisualElementState, LPCWSTR) noexcept override { return S_OK; }
};

static HMODULE Self() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&Self, &m);
    return m;
}

static DWORD WINAPI Snapshot(LPVOID p) {
    winrt::com_ptr<IXamlDiagnostics> diag;
    diag.attach((IXamlDiagnostics*)p);
    auto tree = diag.try_as<IVisualTreeService3>();
    if (tree) {
        auto w = winrt::make_self<Watcher>();
        w->diag = diag;
        // Reports every element once. Afterwards the mod looks by itself.
        tree->AdviseVisualTreeChange(w.get());
        tree->UnadviseVisualTreeChange(w.get());
    }
    return 0;
}

// {5B0C5C1E-6B3E-4C43-9C0B-0A7E5A7B53A1}
static constexpr CLSID kTap = {0x5b0c5c1e, 0x6b3e, 0x4c43, {0x9c, 0x0b, 0x0a, 0x7e, 0x5a, 0x7b, 0x53, 0xa1}};

struct Tap : winrt::implements<Tap, IObjectWithSite, winrt::non_agile> {
    winrt::com_ptr<IUnknown> site;
    HRESULT STDMETHODCALLTYPE SetSite(IUnknown* s) override {
        site.copy_from(s);
        if (site) {
            FreeLibrary(Self());  // Taken by InitializeXamlDiagnosticsEx.
            if (auto d = site.try_as<IXamlDiagnostics>()) {
                // Advising on this thread hangs.
                HANDLE t = CreateThread(nullptr, 0, Snapshot, d.detach(), 0, nullptr);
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

static void Inject() {
    HMODULE udk = GetModuleHandleW(L"Microsoft.Internal.FrameworkUdk.dll");
    auto init = udk ? (decltype(&InitializeXamlDiagnosticsEx))GetProcAddress(udk, "InitializeXamlDiagnosticsEx") : nullptr;
    WCHAR path[MAX_PATH];
    if (!init || !GetModuleFileNameW(Self(), path, MAX_PATH)) {
        Wh_Log(L"No diagnostics: %p %p", udk, init);
        return;
    }
    HRESULT hr = E_FAIL;
    for (int i = 1; i <= 10000; i++) {
        WCHAR name[64];
        wsprintfW(name, L"WinUIVisualDiagConnection%d", i);
        hr = init(name, GetCurrentProcessId(), L"", path, kTap, nullptr);
        if (hr != HRESULT_FROM_WIN32(ERROR_NOT_FOUND)) break;
    }
    Wh_Log(L"Inject: %08X", hr);
}

// The board's window appears some time after the process starts.
static DWORD WINAPI Watch(LPVOID) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    while (!g_found && WaitForSingleObject(g_stop, 3000) == WAIT_TIMEOUT) {
        bool window = false;
        EnumWindows([](HWND h, LPARAM p) -> BOOL {
            DWORD pid = 0;
            GetWindowThreadProcessId(h, &pid);
            if (pid == GetCurrentProcessId() && GetWindowTextLengthW(h)) *(bool*)p = true;
            return TRUE;
        }, (LPARAM)&window);
        if (window) Inject();
    }
    CoUninitialize();
    return 0;
}

BOOL Wh_ModInit() {
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    return g_stop != nullptr;
}
void Wh_ModAfterInit() { g_thread = CreateThread(nullptr, 0, Watch, nullptr, 0, nullptr); }

void Wh_ModUninit() {
    SetEvent(g_stop);
    if (g_thread) {
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
    if (g_queue) {
        g_unloading = true;
        HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (g_queue.TryEnqueue([done] {
                g_timer.Stop();
                g_timer = nullptr;
                g_roots.clear();
                try {
                    Restore();
                } catch (...) {
                }
                if (g_board && IsWindow(g_board)) {
                    WindhawkUtils::RemoveWindowSubclassFromAnyThread(g_board, BoardProc);
                    RECT rc;
                    if (g_w && GetWindowRect(g_board, &rc)) {
                        SetWindowPos(g_board, nullptr, rc.left, rc.bottom - g_bigH, g_bigW, g_bigH,
                                     SWP_NOZORDER | SWP_NOACTIVATE);
                    }
                }
                SetEvent(done);
            })) {
            WaitForSingleObject(done, 5000);
        }
        CloseHandle(done);
        g_queue = nullptr;
    }
    CloseHandle(g_stop);
}
