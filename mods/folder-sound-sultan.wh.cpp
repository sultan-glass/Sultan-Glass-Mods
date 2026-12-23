// ==WindhawkMod==
// @id              folder-sound-sultan
// @name            Folder Sound [Sultan]
// @description     Plays Explorer's "Start Navigation" sound also for a new window, and a sound for "Refresh" in the menu
// @version         1.7.0
// @author          Sultan
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lwinmm -ldwmapi -luser32 -ladvapi32
// @license         GPL-3.0
// ==/WindhawkMod==

// Copyright (C) 2026 Sultan. GNU General Public License v3.0, see LICENSE.

// ==WindhawkModReadme==
/*
# Folder Sound [Sultan]

Explorer plays the "Start Navigation" sound when you go into a folder or back, but not when a folder
opens in a new window. This mod plays the same sound then. The sound is chosen in the Windows sound
settings (File Explorer, Start Navigation).

"Refresh" in the right-click menu has its own sound: File Explorer, event SultanRefresh.

Typing has a quiet click: event SultanTyping. Held Backspace, Delete and arrows click quickly. The mouse wheel clicks at every step: event SultanWheel
(name_1.wav is played in turn with name_2.wav to name_4.wav). Not in full-screen programs (games).
Minimizing, restoring and closing the windows of all programs: SultanMinimize, SultanRestore, SultanClose.
Switching the language with the keyboard plays SultanLangEn or SultanLangRu.
The mod only notices that a key went down; it does not keep or pass on which one.
*/
// ==/WindhawkModReadme==

#include <windows.h>
#include <dwmapi.h>
#include <mmsystem.h>
#include <set>
#include <vector>

static HANDLE g_thread;
static DWORD g_threadId;
static std::set<HWND> g_known;  // Windows that were already seen. The mod's thread only.

static void Play(const wchar_t* key) {
    wchar_t file[MAX_PATH];
    DWORD size = sizeof(file);
    if (RegGetValueW(HKEY_CURRENT_USER, key, nullptr, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ, nullptr, file, &size) ==
            ERROR_SUCCESS && *file) {
        PlaySoundW(file, nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT | SND_SYSTEM);
    }
}

static bool IsRefresh(HMENU menu, UINT id) {
    wchar_t text[64], clean[64];
    if (!GetMenuStringW(menu, id, text, 64, MF_BYCOMMAND)) return false;
    int n = 0;
    for (const wchar_t* p = text; *p && *p != L'\t'; ++p) {
        if (*p != L'&') clean[n++] = *p;
    }
    clean[n] = 0;
    return !wcscmp(clean, L"\u041E\u0431\u043D\u043E\u0432\u0438\u0442\u044C") || !_wcsicmp(clean, L"Refresh");
}

// Explorer asks its menus to return the chosen command.
// After a mouse click the see-through menu mod cancels the menu (0 here) and returns the command itself;
// it leaves the command on the owner window, because either mod's hook can be the outer one.
static BOOL Chosen(HMENU menu, UINT flags, HWND owner, BOOL chosen) {
    if (flags & TPM_RETURNCMD) {
        DWORD error = GetLastError();
        UINT id = chosen ? UINT(chosen) : owner ? UINT(UINT_PTR(GetPropW(owner, L"SultanMenuCommand"))) : 0;
        if (id && IsRefresh(menu, id)) Play(L"AppEvents\\Schemes\\Apps\\Explorer\\SultanRefresh\\.Current");
        SetLastError(error);
    }
    return chosen;
}

static decltype(&TrackPopupMenu) TrackPopupMenu_Original;
static BOOL WINAPI TrackPopupMenu_Hook(HMENU menu, UINT flags, int x, int y, int reserved, HWND owner, const RECT* rc) {
    return Chosen(menu, flags, owner, TrackPopupMenu_Original(menu, flags, x, y, reserved, owner, rc));
}

static decltype(&TrackPopupMenuEx) TrackPopupMenuEx_Original;
static BOOL WINAPI TrackPopupMenuEx_Hook(HMENU menu, UINT flags, int x, int y, HWND owner, LPTPMPARAMS params) {
    return Chosen(menu, flags, owner, TrackPopupMenuEx_Original(menu, flags, x, y, owner, params));
}

static bool IsFolder(HWND hwnd) {
    wchar_t name[32];
    return GetClassNameW(hwnd, name, 32) && !wcscmp(name, L"CabinetWClass");
}

// Explorer prepares windows in advance and keeps them hidden or cloaked.
static bool IsSeen(HWND hwnd) {
    DWORD cloaked = 0;
    DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));
    return IsWindowVisible(hwnd) && !cloaked;
}

static void CALLBACK OnEvent(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG object, LONG child, DWORD, DWORD) {
    if (object != OBJID_WINDOW || child || !hwnd) return;
    if (event == EVENT_OBJECT_DESTROY) {
        g_known.erase(hwnd);
        return;
    }
    if (!IsFolder(hwnd) || !IsSeen(hwnd) || !g_known.insert(hwnd).second) return;
    Play(L"AppEvents\\Schemes\\Apps\\Explorer\\Navigating\\.Current");
}

// --- Windows of all programs: minimize, restore, close --------------------
bool IsFullScreen();
static std::set<HWND> g_windows;  // Windows that the user has seen in front. The mod's thread only.

static bool IsMain(HWND hwnd) {
    if (!IsWindowVisible(hwnd) || GetAncestor(hwnd, GA_ROOT) != hwnd || GetWindow(hwnd, GW_OWNER)) return false;
    if (GetWindowLongW(hwnd, GWL_EXSTYLE) & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) return false;
    LONG style = GetWindowLongW(hwnd, GWL_STYLE);
    return (style & WS_MINIMIZEBOX) || (style & (WS_CAPTION | WS_SYSMENU)) == (WS_CAPTION | WS_SYSMENU);
}

static void CALLBACK OnWindow(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG object, LONG child, DWORD, DWORD) {
    if (object != OBJID_WINDOW || child || !hwnd) return;
    const wchar_t* key = nullptr;
    if (event == EVENT_SYSTEM_FOREGROUND || event == EVENT_OBJECT_SHOW) {
        // A new window comes to the front first and becomes visible after that.
        if ((event == EVENT_SYSTEM_FOREGROUND || GetForegroundWindow() == hwnd) && IsMain(hwnd)) g_windows.insert(hwnd);
        return;
    }
    if ((event == EVENT_SYSTEM_MINIMIZESTART || event == EVENT_SYSTEM_MINIMIZEEND) && IsMain(hwnd)) g_windows.insert(hwnd);
    if (event == EVENT_SYSTEM_MINIMIZESTART) {
        if (IsMain(hwnd)) key = L"AppEvents\\Schemes\\Apps\\Explorer\\SultanMinimize\\.Current";
    } else if (event == EVENT_SYSTEM_MINIMIZEEND) {
        if (IsMain(hwnd)) key = L"AppEvents\\Schemes\\Apps\\Explorer\\SultanRestore\\.Current";
    } else if ((event == EVENT_OBJECT_DESTROY || event == EVENT_OBJECT_HIDE) && g_windows.erase(hwnd)) {
        key = L"AppEvents\\Schemes\\Apps\\Explorer\\SultanClose\\.Current";
    }
    if (!key) return;
    // Only the Explorer with the taskbar plays.
    DWORD pid = 0;
    HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (tray) GetWindowThreadProcessId(tray, &pid);
    if (pid != GetCurrentProcessId()) return;
    // "Show desktop" minimizes many windows at once: one sound.
    static ULONGLONG last;
    ULONGLONG now = GetTickCount64();
    if (now - last < 250 || IsFullScreen()) return;
    last = now;
    Play(key);
}

static DWORD WINAPI Watch(void* ready) {
    MSG msg;
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
    EnumWindows([](HWND hwnd, LPARAM) -> BOOL {
        if (IsFolder(hwnd) && IsSeen(hwnd)) g_known.insert(hwnd);
        if (IsSeen(hwnd) && IsMain(hwnd)) g_windows.insert(hwnd);
        return TRUE;
    }, 0);
    DWORD pid = GetCurrentProcessId();
    HWINEVENTHOOK shown = SetWinEventHook(EVENT_OBJECT_DESTROY, EVENT_OBJECT_SHOW, nullptr, OnEvent, pid, 0, WINEVENT_OUTOFCONTEXT);
    HWINEVENTHOOK uncloaked = SetWinEventHook(EVENT_OBJECT_UNCLOAKED, EVENT_OBJECT_UNCLOAKED, nullptr, OnEvent, pid, 0, WINEVENT_OUTOFCONTEXT);
    HWINEVENTHOOK all[] = {
        SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, OnWindow, 0, 0, WINEVENT_OUTOFCONTEXT),
        SetWinEventHook(EVENT_SYSTEM_MINIMIZESTART, EVENT_SYSTEM_MINIMIZEEND, nullptr, OnWindow, 0, 0, WINEVENT_OUTOFCONTEXT),
        SetWinEventHook(EVENT_OBJECT_DESTROY, EVENT_OBJECT_HIDE, nullptr, OnWindow, 0, 0, WINEVENT_OUTOFCONTEXT)};
    SetEvent(ready);
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) DispatchMessageW(&msg);
    for (auto h : all) if (h) UnhookWinEvent(h);
    if (shown) UnhookWinEvent(shown);
    if (uncloaked) UnhookWinEvent(uncloaked);
    return 0;
}

// --- Typing ---------------------------------------------------------------
// The hook only posts "a key went down" to a second thread, which keeps the sound device open while
// the user types: PlaySound would be late and would cut the previous click.
static HANDLE g_keyThread, g_clickThread;
static DWORD g_keyThreadId, g_clickThreadId;
static DWORD g_down[256];  // When a held key was last reported down, 0 = up. Hook thread only.
static int g_wheel;          // Part of a step that a smooth wheel has turned. Hook thread only.
constexpr UINT kClick = WM_APP + 1, kWheel = WM_APP + 2, kModifier = WM_APP + 3;

// Every key of the keyboard, but not mouse buttons, volume and media keys, or text sent by programs.
static bool HasClick(DWORD vk) {
    return vk >= VK_BACK && vk != 0xFF && vk != VK_PACKET && vk != VK_SLEEP && !(vk >= VK_BROWSER_BACK && vk <= VK_LAUNCH_APP2);
}

static bool Repeats(DWORD vk) { return vk == VK_BACK || vk == VK_DELETE || (vk >= VK_LEFT && vk <= VK_DOWN); }

static bool IsModifier(DWORD vk) { return (vk >= VK_LSHIFT && vk <= VK_RMENU) || vk == VK_LWIN || vk == VK_RWIN || vk == VK_CAPITAL; }

static LRESULT CALLBACK OnKey(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
        DWORD vk = reinterpret_cast<KBDLLHOOKSTRUCT*>(lp)->vkCode & 0xFF;
        bool down = wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN;
        DWORD now = GetTickCount() | 1;
        // The lock screen swallows "up" (Win+L), so an old "down" doesn't count.
        bool again = g_down[vk] && now - g_down[vk] < 1500;
        g_down[vk] = down ? now : 0;
        if (IsModifier(vk) && !(down && again)) PostThreadMessageW(g_clickThreadId, kModifier, down, 0);
        if (down && HasClick(vk) && (!again || Repeats(vk))) PostThreadMessageW(g_clickThreadId, kClick, again, 0);
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}

static LRESULT CALLBACK OnMouse(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION && wp == WM_MOUSEWHEEL) {
        int turn = short(HIWORD(reinterpret_cast<MSLLHOOKSTRUCT*>(lp)->mouseData));
        if ((turn > 0) != (g_wheel > 0)) g_wheel = 0;
        g_wheel += turn;
        if (abs(g_wheel) >= WHEEL_DELTA) {
            g_wheel %= WHEEL_DELTA;
            PostThreadMessageW(g_clickThreadId, kWheel, 0, 0);
        }
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}

bool IsFullScreen() {
    HWND hwnd = GetForegroundWindow();
    RECT rc;
    MONITORINFO monitor{sizeof(monitor)};
    wchar_t name[32] = L"";
    if (!hwnd || !GetWindowRect(hwnd, &rc)) return false;
    GetClassNameW(hwnd, name, 32);
    if (!wcscmp(name, L"Progman") || !wcscmp(name, L"WorkerW")) return false;
    // A maximized window with a caption also reaches past the edges.
    if ((GetWindowLongW(hwnd, GWL_STYLE) & WS_CAPTION) == WS_CAPTION) return false;
    return GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor) && rc.left <= monitor.rcMonitor.left &&
           rc.top <= monitor.rcMonitor.top && rc.right >= monitor.rcMonitor.right && rc.bottom >= monitor.rcMonitor.bottom;
}

// Reads a plain 16-bit PCM file.
static bool ReadWave(const wchar_t* file, WAVEFORMATEX& format, std::vector<char>& data) {
    data.clear();
    HMMIO io = mmioOpenW(const_cast<wchar_t*>(file), nullptr, MMIO_READ | MMIO_ALLOCBUF);
    if (!io) return false;
    MMCKINFO riff{}, chunk{};
    riff.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    format = {};
    if (!mmioDescend(io, &riff, nullptr, MMIO_FINDRIFF)) {
        chunk.ckid = mmioFOURCC('f', 'm', 't', ' ');
        if (!mmioDescend(io, &chunk, &riff, MMIO_FINDCHUNK) && chunk.cksize >= 16 &&
            mmioRead(io, reinterpret_cast<char*>(&format), 16) == 16 && !mmioAscend(io, &chunk, 0)) {
            chunk.ckid = mmioFOURCC('d', 'a', 't', 'a');
            if (format.wFormatTag == WAVE_FORMAT_PCM && !mmioDescend(io, &chunk, &riff, MMIO_FINDCHUNK) && chunk.cksize < 2000000) {
                data.resize(chunk.cksize);
                if (mmioRead(io, data.data(), chunk.cksize) != LONG(chunk.cksize)) data.clear();
            }
        }
    }
    mmioClose(io, 0);
    return !data.empty();
}

// One event's clicks: four voices, so that a new click doesn't cut the previous one.
struct Bank {
    static constexpr int kVoices = 4;
    const wchar_t* key;
    bool loaded = false;
    int next = 0;
    HWAVEOUT out[kVoices]{};
    WAVEHDR head[kVoices]{};
    WAVEFORMATEX format[kVoices]{};
    std::vector<char> data[kVoices];

    void Load() {
        wchar_t file[MAX_PATH];
        DWORD size = sizeof(file);
        for (auto& d : data) d.clear();
        loaded = true;
        if (RegGetValueW(HKEY_CURRENT_USER, key, nullptr, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ, nullptr, file, &size) !=
                ERROR_SUCCESS || !*file || !ReadWave(file, format[0], data[0])) {
            return;
        }
        size_t n = wcslen(file);
        bool series = n > 6 && !_wcsicmp(file + n - 6, L"_1.wav");
        for (int i = 1; i < kVoices; ++i) {
            if (series) file[n - 5] = wchar_t(L'1' + i);
            if (!series || !ReadWave(file, format[i], data[i])) {
                format[i] = format[0];
                data[i] = data[0];
            }
        }
    }

    void Click() {
        if (!loaded) Load();
        int i = next;
        next = (next + 1) % kVoices;
        if (data[i].empty()) return;
        if (!out[i]) {
            if (waveOutOpen(&out[i], WAVE_MAPPER, &format[i], 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
                out[i] = nullptr;
                return;
            }
            head[i] = {};
            head[i].lpData = data[i].data();
            head[i].dwBufferLength = DWORD(data[i].size());
            waveOutPrepareHeader(out[i], &head[i], sizeof(WAVEHDR));
        }
        waveOutReset(out[i]);
        waveOutWrite(out[i], &head[i], sizeof(WAVEHDR));
    }

    void Close() {
        for (int i = 0; i < kVoices; ++i) {
            if (!out[i]) continue;
            waveOutReset(out[i]);
            waveOutUnprepareHeader(out[i], &head[i], sizeof(WAVEHDR));
            waveOutClose(out[i]);
            out[i] = nullptr;
        }
        loaded = false;
    }
};

// The keyboard language of the window in front.
static LANGID LanguageOf(HWND hwnd) {
    DWORD thread = GetWindowThreadProcessId(hwnd, nullptr);
    GUITHREADINFO info{sizeof(info)};
    if (GetGUIThreadInfo(thread, &info) && info.hwndFocus) thread = GetWindowThreadProcessId(info.hwndFocus, nullptr);
    return LOWORD(GetKeyboardLayout(thread));
}

static DWORD WINAPI Clicks(void* ready) {
    Bank english{L"AppEvents\\Schemes\\Apps\\Explorer\\SultanLangEn\\.Current"};
    Bank russian{L"AppEvents\\Schemes\\Apps\\Explorer\\SultanLangRu\\.Current"};
    HWND front = nullptr;  // The window and its language when Alt, Shift, Win... went down.
    LANGID before = 0;
    UINT_PTR look = 0;     // After the key is up: a few looks whether the language changed.
    int looks = 0;
    Bank keys{L"AppEvents\\Schemes\\Apps\\Explorer\\SultanTyping\\.Current"};
    Bank wheel{L"AppEvents\\Schemes\\Apps\\Explorer\\SultanWheel\\.Current"};
    UINT_PTR timer = 0;
    DWORD lastWheel = 0, lastKey = 0;
    MSG msg;
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
    SetEvent(ready);
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_TIMER && look && msg.wParam == look) {
            HWND now = GetForegroundWindow();
            LANGID after = now && now == front ? LanguageOf(now) : 0;
            bool changed = after && before && after != before;
            if (changed || !after || ++looks >= 8) {
                KillTimer(nullptr, look);
                look = 0;
            }
            if (changed) {
                before = after;
                if (!IsFullScreen()) {
                    timer = SetTimer(nullptr, timer, 5000, nullptr);
                    (PRIMARYLANGID(after) == LANG_RUSSIAN ? russian : english).Click();
                }
            }
        } else if (msg.message == kModifier) {
            if (msg.wParam) {
                if (!look) {
                    front = GetForegroundWindow();
                    before = front ? LanguageOf(front) : 0;
                }
            } else {
                looks = 0;
                look = SetTimer(nullptr, look, 60, nullptr);
            }
        } else if (msg.message == WM_TIMER) {  // Quiet: let the device sleep; a new sound or device is picked up later.
            KillTimer(nullptr, timer);
            timer = 0;
            keys.Close();
            wheel.Close();
            english.Close();
            russian.Close();
        } else if (msg.message == kClick) {
            if (msg.wParam && msg.time - lastKey < 45) continue;  // Every second repeat: 30 a second would buzz.
            if (IsFullScreen()) continue;
            timer = SetTimer(nullptr, timer, 5000, nullptr);
            lastKey = msg.time;
            keys.Click();
        } else if (msg.message == kWheel) {
            // A fast spin would become a buzz.
            if (msg.time - lastWheel < 30 || IsFullScreen()) continue;
            lastWheel = msg.time;
            timer = SetTimer(nullptr, timer, 5000, nullptr);
            wheel.Click();
        }
    }
    keys.Close();
    wheel.Close();
    english.Close();
    russian.Close();
    return 0;
}

static DWORD WINAPI Keys(void* ready) {
    MSG msg;
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    SetEvent(ready);
    // Only the Explorer with the taskbar listens. It may still be starting.
    HHOOK hook = nullptr, mouse = nullptr;
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&OnKey), &self);
    UINT_PTR timer = SetTimer(nullptr, 0, 1000, nullptr);
    int tries = 0;
    PostThreadMessageW(GetCurrentThreadId(), WM_TIMER, timer, 0);
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message != WM_TIMER) continue;
        if (!hook) {
            DWORD pid = 0;
            HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
            if (tray) GetWindowThreadProcessId(tray, &pid);
            if (pid == GetCurrentProcessId()) hook = SetWindowsHookExW(WH_KEYBOARD_LL, OnKey, self, 0);
            if (!hook) {
                if (pid || ++tries > 60) KillTimer(nullptr, timer);
                continue;
            }
        }
        // The mouse hook sees every movement, so games run without it.
        bool game = IsFullScreen();
        if (game && mouse) {
            UnhookWindowsHookEx(mouse);
            mouse = nullptr;
        } else if (!game && !mouse) {
            mouse = SetWindowsHookExW(WH_MOUSE_LL, OnMouse, self, 0);
        }
    }
    if (mouse) UnhookWindowsHookEx(mouse);
    if (hook) UnhookWindowsHookEx(hook);
    return 0;
}

static HANDLE StartThread(LPTHREAD_START_ROUTINE run, DWORD* id) {
    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE thread = CreateThread(nullptr, 0, run, ready, 0, id);
    if (thread) WaitForSingleObject(ready, 3000);
    return thread;
}

static void StopThread(HANDLE thread, DWORD id) {
    if (!thread) return;
    PostThreadMessageW(id, WM_QUIT, 0, 0);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
}

BOOL Wh_ModInit() {
    if (!Wh_SetFunctionHook((void*)TrackPopupMenuEx, (void*)TrackPopupMenuEx_Hook, (void**)&TrackPopupMenuEx_Original) ||
        !Wh_SetFunctionHook((void*)TrackPopupMenu, (void*)TrackPopupMenu_Hook, (void**)&TrackPopupMenu_Original)) {
        Wh_Log(L"Menu hook failed");
    }
    g_clickThread = StartThread(Clicks, &g_clickThreadId);
    if (g_clickThread) g_keyThread = StartThread(Keys, &g_keyThreadId);
    g_thread = StartThread(Watch, &g_threadId);
    return g_thread != nullptr;
}

void Wh_ModUninit() {
    StopThread(g_keyThread, g_keyThreadId);
    StopThread(g_clickThread, g_clickThreadId);
    StopThread(g_thread, g_threadId);
    PlaySoundW(nullptr, nullptr, 0);
}
