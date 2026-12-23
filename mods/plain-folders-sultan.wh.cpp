// ==WindhawkMod==
// @id              plain-folders-sultan
// @name            Plain Folders [Sultan]
// @description     Folders show their own icon at every size, not the yellow picture with their contents
// @version         1.0.0
// @author          Sultan
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lole32 -luuid
// @license         GPL-3.0
// ==/WindhawkMod==

// Copyright (C) 2026 Sultan. GNU General Public License v3.0, see LICENSE.

// ==WindhawkModReadme==
/*
# Plain Folders [Sultan]

At medium and larger sizes Explorer asks the thumbnail cache for a picture of a folder, which is always drawn on
a yellow folder. This mod answers "no picture" for folders, so their icon is shown. Files are not affected.
*/
// ==/WindhawkModReadme==

#include <windows.h>
#include <shobjidl.h>
#include <thumbcache.h>

using GetThumbnail_t = HRESULT(STDMETHODCALLTYPE*)(void*, IShellItem*, UINT, WTS_FLAGS, ISharedBitmap**, WTS_CACHEFLAGS*, WTS_THUMBNAILID*);
static GetThumbnail_t g_original[2];

static bool IsPlainFolder(IShellItem* item) {
    SFGAOF a = 0;  // Archives are folders and files at once: they keep their picture.
    return item && SUCCEEDED(item->GetAttributes(SFGAO_FOLDER | SFGAO_STREAM | SFGAO_FILESYSTEM, &a)) &&
           (a & SFGAO_FOLDER) && (a & SFGAO_FILESYSTEM) && !(a & SFGAO_STREAM);
}

template <int N>
static HRESULT STDMETHODCALLTYPE GetThumbnail(void* self, IShellItem* item, UINT size, WTS_FLAGS flags, ISharedBitmap** bitmap,
                                              WTS_CACHEFLAGS* out, WTS_THUMBNAILID* id) {
    if (IsPlainFolder(item)) {
        if (bitmap) *bitmap = nullptr;
        return WTS_E_FAILEDEXTRACTION;
    }
    return g_original[N](self, item, size, flags, bitmap, out, id);
}

static void* Method(REFCLSID clsid) {
    IThumbnailCache* cache = nullptr;
    HRESULT hr = CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&cache));
    if (FAILED(hr)) {
        Wh_Log(L"no cache object %08X", hr);
        return nullptr;
    }
    void* method = (*reinterpret_cast<void***>(cache))[3];
    cache->Release();
    return method;
}

static DWORD WINAPI Find(void* found) {
    static const CLSID local = {0x50ef4544, 0xac9f, 0x4a8e, {0xb2, 0x1b, 0x8a, 0x26, 0x18, 0x0d, 0xb1, 0x3f}};
    static const CLSID ui = {0x7efc002a, 0x071f, 0x4ce7, {0xb2, 0x65, 0xf4, 0xb4, 0x26, 0x3d, 0x2f, 0xd2}};
    void** m = static_cast<void**>(found);
    if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) {
        m[0] = Method(local);
        m[1] = Method(ui);
        CoUninitialize();
    }
    return 0;
}

BOOL Wh_ModInit() {
    void* m[2]{};
    LoadLibraryW(L"thumbcache.dll");  // Stays loaded: its functions are hooked.
    HANDLE thread = CreateThread(nullptr, 0, Find, m, 0, nullptr);
    if (!thread) return FALSE;
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    Wh_Log(L"%p %p", m[0], m[1]);
    if (m[0]) Wh_SetFunctionHook(m[0], reinterpret_cast<void*>(GetThumbnail<0>), reinterpret_cast<void**>(&g_original[0]));
    if (m[1] && m[1] != m[0]) Wh_SetFunctionHook(m[1], reinterpret_cast<void*>(GetThumbnail<1>), reinterpret_cast<void**>(&g_original[1]));
    return m[0] || m[1];
}
