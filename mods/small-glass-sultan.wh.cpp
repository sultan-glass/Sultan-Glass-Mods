// ==WindhawkMod==
// @id              small-glass-sultan
// @name            Tray And Volume Glass [Sultan]
// @description     See-through hidden tray icons and volume bar
// @version         1.0.0
// @author          Sultan
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lole32 -loleaut32 -lruntimeobject -luser32 -ldwmapi -ldxguid
// @license         GPL-3.0
// ==/WindhawkMod==

// Copyright (C) 2026 Sultan. GNU General Public License v3.0, see LICENSE.
// Parts follow the code of m417z's Windhawk mods and TranslucentTB (both GPL-3.0).

// ==WindhawkModReadme==
/*
# Tray And Volume Glass [Sultan]

The panel of the hidden tray icons and the volume (brightness...) bar show the blurred screen behind
them, 10% darker, like the right-click menu.
*/
// ==/WindhawkModReadme==

// The TAP code and the effect classes come from m417z's stylers (GNU GPL v3) and TranslucentTB.

#include <windhawk_api.h>
#include <windows.h>
#undef GetCurrentTime
#include <initguid.h>
#include <d2d1_1.h>
#include <d2d1effects.h>
#include <dwmapi.h>
#include <ocidl.h>
#include <xamlom.h>
#include <algorithm>
#include <atomic>
#include <memory>
#include <utility>
#include <cmath>
#include <functional>
#include <string>
#include <string_view>
#include <vector>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Effects.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.UI.Composition.h>
#include <winrt/Windows.UI.Xaml.Hosting.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.UI.Xaml.Automation.h>
#include <winrt/Windows.UI.Xaml.Automation.Peers.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Controls.Primitives.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.h>


namespace wf = winrt::Windows::Foundation;
namespace wuc = winrt::Windows::UI::Composition;
namespace wge = winrt::Windows::Graphics::Effects;
namespace wux = winrt::Windows::UI::Xaml;
namespace wuxc = wux::Controls;
namespace wuxm = wux::Media;

// clang-format off
template <> inline constexpr winrt::guid winrt::impl::guid_v<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>{
    winrt::impl::guid_v<winrt::Windows::Foundation::IPropertyValue>
};

// windows.graphics.effects.interop.h
#ifndef BUILD_WINDOWS
namespace ABI {
#endif
namespace Windows {
namespace Graphics {
namespace Effects {

typedef interface IGraphicsEffectSource                         IGraphicsEffectSource;
typedef interface IGraphicsEffectD2D1Interop                    IGraphicsEffectD2D1Interop;


typedef enum GRAPHICS_EFFECT_PROPERTY_MAPPING
{
    GRAPHICS_EFFECT_PROPERTY_MAPPING_UNKNOWN,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORX,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORY,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORZ,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORW,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_RECT_TO_VECTOR4,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_RADIANS_TO_DEGREES,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLORMATRIX_ALPHA_MODE,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLOR_TO_VECTOR3,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLOR_TO_VECTOR4
} GRAPHICS_EFFECT_PROPERTY_MAPPING;

//+-----------------------------------------------------------------------------
//
//  Interface:
//      IGraphicsEffectD2D1Interop
//
//  Synopsis:
//      An interface providing a Interop counterpart to IGraphicsEffect
//      and allowing for metadata queries.
//
//------------------------------------------------------------------------------

#undef INTERFACE
#define INTERFACE IGraphicsEffectD2D1Interop
DECLARE_INTERFACE_IID_(IGraphicsEffectD2D1Interop, IUnknown, "2FC57384-A068-44D7-A331-30982FCF7177")
{
    STDMETHOD(GetEffectId)(
        _Out_ GUID * id
        ) PURE;

    STDMETHOD(GetNamedPropertyMapping)(
        LPCWSTR name,
        _Out_ UINT * index,
        _Out_ GRAPHICS_EFFECT_PROPERTY_MAPPING * mapping
        ) PURE;

    STDMETHOD(GetPropertyCount)(
        _Out_ UINT * count
        ) PURE;

    STDMETHOD(GetProperty)(
        UINT index,
        _Outptr_ winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue> ** value
        ) PURE;

    STDMETHOD(GetSource)(
        UINT index,
        _Outptr_ IGraphicsEffectSource ** source
        ) PURE;

    STDMETHOD(GetSourceCount)(
        _Out_ UINT * count
        ) PURE;
};


} // namespace Effects
} // namespace Graphics
} // namespace Windows
#ifndef BUILD_WINDOWS
} // namespace ABI
#endif

template <> inline constexpr winrt::guid winrt::impl::guid_v<ABI::Windows::Graphics::Effects::IGraphicsEffectD2D1Interop>{
    0x2FC57384, 0xA068, 0x44D7, { 0xA3, 0x31, 0x30, 0x98, 0x2F, 0xCF, 0x71, 0x77 }
};


////////////////////////////////////////////////////////////////////////////////

namespace awge = ABI::Windows::Graphics::Effects;

// ColorMatrixEffect.h
struct ColorMatrixEffect : winrt::implements<ColorMatrixEffect, wge::IGraphicsEffect, wge::IGraphicsEffectSource, awge::IGraphicsEffectD2D1Interop>
{
public:
    // IGraphicsEffectD2D1Interop
    HRESULT STDMETHODCALLTYPE GetEffectId(GUID* id) noexcept override;
    HRESULT STDMETHODCALLTYPE GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept override;
    HRESULT STDMETHODCALLTYPE GetPropertyCount(UINT* count) noexcept override;
    HRESULT STDMETHODCALLTYPE GetProperty(UINT index, winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) noexcept override;
    HRESULT STDMETHODCALLTYPE GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept override;
    HRESULT STDMETHODCALLTYPE GetSourceCount(UINT* count) noexcept override;

    // IGraphicsEffect
    winrt::hstring Name();
    void Name(winrt::hstring name);

    wge::IGraphicsEffectSource Source{nullptr};

    // D2D1_MATRIX_5X4_F: 5 rows x 4 columns (20 floats), initialized to identity.
    float Matrix[20] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1,
        0, 0, 0, 0,
    };

    uint32_t AlphaMode = D2D1_COLORMATRIX_ALPHA_MODE_PREMULTIPLIED;
    bool ClampOutput = false;
private:
    winrt::hstring m_name = L"ColorMatrixEffect";
};

// ColorMatrixEffect.cpp
HRESULT ColorMatrixEffect::GetEffectId(GUID* id) noexcept
{
    if (!id)
    {
        return E_INVALIDARG;
    }

    *id = CLSID_D2D1ColorMatrix;
    return S_OK;
}

HRESULT ColorMatrixEffect::GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept
{
    if (!index || !mapping)
    {
        return E_INVALIDARG;
    }

    const std::wstring_view nameView(name);
    if (nameView == L"ColorMatrix")
    {
        *index = D2D1_COLORMATRIX_PROP_COLOR_MATRIX;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }

    if (nameView == L"AlphaMode")
    {
        *index = D2D1_COLORMATRIX_PROP_ALPHA_MODE;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }

    if (nameView == L"ClampOutput")
    {
        *index = D2D1_COLORMATRIX_PROP_CLAMP_OUTPUT;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }

    return E_INVALIDARG;
}

HRESULT ColorMatrixEffect::GetPropertyCount(UINT* count) noexcept
{
    if (!count)
    {
        return E_INVALIDARG;
    }

    *count = 3;
    return S_OK;
}

HRESULT ColorMatrixEffect::GetProperty(UINT index, winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) noexcept try
{
    if (!value)
    {
        return E_INVALIDARG;
    }

    switch (index)
    {
        case D2D1_COLORMATRIX_PROP_COLOR_MATRIX:
            *value = wf::PropertyValue::CreateSingleArray(
                winrt::array_view<const float>(Matrix, Matrix + 20)
            ).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        case D2D1_COLORMATRIX_PROP_ALPHA_MODE:
            *value = wf::PropertyValue::CreateUInt32(AlphaMode).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        case D2D1_COLORMATRIX_PROP_CLAMP_OUTPUT:
            *value = wf::PropertyValue::CreateBoolean(ClampOutput).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        default:
            return E_BOUNDS;
    }

    return S_OK;
}
catch (...)
{
    return winrt::to_hresult();
}

HRESULT ColorMatrixEffect::GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept
{
    if (!source)
    {
        return E_INVALIDARG;
    }

    if (index == 0 && Source)
    {
        winrt::copy_to_abi(Source, *reinterpret_cast<void**>(source));
        return S_OK;
    }

    return E_BOUNDS;
}

HRESULT ColorMatrixEffect::GetSourceCount(UINT* count) noexcept
{
    if (!count)
    {
        return E_INVALIDARG;
    }

    *count = 1;
    return S_OK;
}

winrt::hstring ColorMatrixEffect::Name()
{
    return m_name;
}

void ColorMatrixEffect::Name(winrt::hstring name)
{
    m_name = name;
}

// clang-format on

constexpr float kLight = 0.9f;  // 10% black, as in the menu.

struct GlassBrush : wuxm::XamlCompositionBrushBaseT<GlassBrush> {
    wuc::Compositor compositor;
    GlassBrush(wuc::Compositor const& c) : compositor(c) {}
    void OnConnected() {
        if (CompositionBrush()) return;
        auto dim = winrt::make_self<ColorMatrixEffect>();
        dim->Source = wuc::CompositionEffectSourceParameter(L"backdrop");
        for (auto& v : dim->Matrix) v = 0;
        dim->Matrix[0] = dim->Matrix[5] = dim->Matrix[10] = kLight;
        dim->Matrix[15] = 1;
        auto brush = compositor.CreateEffectFactory(*dim).CreateBrush();
        brush.SetSourceParameter(L"backdrop", compositor.CreateHostBackdropBrush());
        CompositionBrush(brush);
    }
    void OnDisconnected() {
        if (auto b = CompositionBrush()) {
            b.Close();
            CompositionBrush(nullptr);
        }
    }
};

static std::atomic<bool> g_unloading, g_found;
static std::atomic<int> g_advising;

struct Panel {
    winrt::weak_ref<wux::FrameworkElement> element;
    winrt::Windows::UI::Core::CoreDispatcher dispatcher{nullptr};
    wux::DependencyProperty property{nullptr};
    wf::IInspectable old{nullptr};
    wuxm::Brush mine{nullptr};
    int64_t token;
};
static SRWLOCK g_lock = SRWLOCK_INIT;
[[clang::no_destroy]] static std::vector<std::shared_ptr<Panel>> g_panels;

// Lets the windows of this thread see what is behind them.
static void AllowBackdrop() {
    EnumThreadWindows(GetCurrentThreadId(), [](HWND h, LPARAM) -> BOOL {
        wchar_t name[64];
        if (GetClassNameW(h, name, 64) && wcscmp(name, L"Shell_TrayWnd") && wcscmp(name, L"Shell_SecondaryTrayWnd") &&
            FindWindowExW(h, nullptr, L"Windows.UI.Composition.DesktopWindowContentBridge", nullptr)) {
            BOOL on = TRUE;
            HRESULT hr = DwmSetWindowAttribute(h, 17 /* DWMWA_USE_HOSTBACKDROPBRUSH */, &on, sizeof(on));
            Wh_Log(L"Backdrop %s %08X", name, hr);
        }
        return TRUE;
    }, 0);
}

static void MakeGlass(wux::FrameworkElement const& e) {
    auto p = std::make_shared<Panel>();
    p->property = e.try_as<wuxc::Border>() ? wuxc::Border::BackgroundProperty() : wuxc::Panel::BackgroundProperty();
    AcquireSRWLockExclusive(&g_lock);
    std::erase_if(g_panels, [](auto& x) { return !x->element.get(); });
    bool known = false;
    for (auto& x : g_panels) known |= x->element.get() == e;
    ReleaseSRWLockExclusive(&g_lock);
    if (known) return;
    AllowBackdrop();
    p->element = winrt::make_weak(e);
    p->dispatcher = e.Dispatcher();
    p->old = e.ReadLocalValue(p->property);
    p->mine = winrt::make<GlassBrush>(wux::Hosting::ElementCompositionPreview::GetElementVisual(e).Compositor());
    e.SetValue(p->property, p->mine);
    // Windows sets its own brush again when the theme changes.
    std::weak_ptr<Panel> weak = p;
    p->token = e.RegisterPropertyChangedCallback(p->property, [weak](wux::DependencyObject const& o, wux::DependencyProperty const& d) {
        auto p = weak.lock();
        if (!p || g_unloading || o.GetValue(d) == p->mine) return;
        p->old = o.ReadLocalValue(d);
        o.SetValue(d, p->mine);
    });
    AcquireSRWLockExclusive(&g_lock);
    g_panels.push_back(p);
    ReleaseSRWLockExclusive(&g_lock);
    Wh_Log(L"Glass on %s", e.Name().c_str());
}

static void Restore(Panel& p) {
    if (auto e = p.element.get()) {
        e.UnregisterPropertyChangedCallback(p.property, p.token);
        if (p.old == wux::DependencyProperty::UnsetValue()) e.ClearValue(p.property);
        else e.SetValue(p.property, p.old);
    }
    p.mine = nullptr;
    p.old = nullptr;
}

// ---------------------------------------------------------------- injection
static HANDLE g_stop, g_thread;

struct Watcher : winrt::implements<Watcher, IVisualTreeServiceCallback2, winrt::non_agile> {
    winrt::com_ptr<IXamlDiagnostics> diag;
    HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation, VisualElement e, VisualMutationType type) override try {
        if (type != Add || g_unloading || !e.Name || (wcscmp(e.Name, L"OverflowFlyoutBackgroundBorder") && wcscmp(e.Name, L"ConfirmatorMainGrid"))) return S_OK;
        winrt::Windows::Foundation::IInspectable o;
        if (FAILED(diag->GetIInspectableFromHandle(e.Handle, reinterpret_cast<::IInspectable**>(winrt::put_abi(o))))) return S_OK;
        if (auto f = o.try_as<wux::FrameworkElement>()) MakeGlass(f);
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
        // The two panels are made when they are first shown, so keep listening.
        tree->AdviseVisualTreeChange(w.get());
        WaitForSingleObject(g_stop, INFINITE);
        tree->UnadviseVisualTreeChange(w.get());
    }
    g_advising--;
    return 0;
}

// {5D1E7A44-6B43-4D0C-8F0B-2A8E3B8C5D17}
static constexpr CLSID kTap = {0x5d1e7a44, 0x6b43, 0x4d0c, {0x8f, 0x0b, 0x2a, 0x8e, 0x3b, 0x8c, 0x5d, 0x17}};

struct Tap : winrt::implements<Tap, IObjectWithSite, winrt::non_agile> {
    winrt::com_ptr<IUnknown> site;
    HRESULT STDMETHODCALLTYPE SetSite(IUnknown* s) override {
        site.copy_from(s);
        if (site) {
            FreeLibrary(Self());  // Taken by InitializeXamlDiagnosticsEx.
            if (auto d = site.try_as<IXamlDiagnostics>()) {
                // Advising on this thread hangs.
                g_advising++;
                HANDLE t = CreateThread(nullptr, 0, Advise, d.detach(), 0, nullptr);
                if (t) CloseHandle(t);
                else g_advising--;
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
        if (SUCCEEDED(hr)) g_found = true;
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
    for (int i = 0; i < 100 && g_advising; i++) Sleep(50);
    Sleep(50);
    for (auto& p : g_panels) {
        HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        try {
            p->dispatcher.RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::High, [p, done] {
                try {
                    Restore(*p);
                } catch (...) {
                }
                SetEvent(done);
            });
            WaitForSingleObject(done, 5000);
        } catch (...) {
        }
        CloseHandle(done);
    }
    Sleep(100);
    g_panels.clear();
    CloseHandle(g_stop);
}
