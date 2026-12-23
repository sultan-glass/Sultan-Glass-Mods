// Copyright (C) 2026 Sultan. GNU General Public License v3.0, see LICENSE.
// Sultan Net: the window above the clock and the watching thread.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Runtime.InteropServices;
using System.Security.Principal;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Shapes;
using System.Windows.Threading;

[assembly: System.Reflection.AssemblyTitle("Sultan Net")]
[assembly: System.Reflection.AssemblyProduct("Sultan Net")]
[assembly: System.Reflection.AssemblyVersion("1.0.0.0")]

namespace SultanNet {

// Everything about the lines. One thread watches, the window only reads.
class Watcher {
    public readonly List<Line> Lines = new List<Line>();   // lock (Lines)
    public Line Active;
    public volatile bool Auto = Settings.Get("auto", "1") == "1", Testing, Joining;
    // A message; a failure is shown for a minute, a switch stays.
    volatile string note = ""; DateTime noteAt;
    public string Note {
        get { return note != "" && !char.IsDigit(note[0]) && !Joining && (DateTime.Now - noteAt).TotalSeconds > 60 ? "" : note; }
        set { noteAt = DateTime.Now; note = value; }
    }
    public double TestValue; public bool TestUp; public string TestLine;
    public event Action<string> Switched;
    readonly bool admin, demo;
    string manual, layout = "", preferred = Settings.Get("line", "");
    DateTime lastSwitch = DateTime.MinValue, lastJoin = DateTime.MinValue, lastCompare = DateTime.MinValue;
    volatile bool stop;
    readonly AutoResetEvent wake = new AutoResetEvent(false);
    readonly List<Line> work = new List<Line>();
    readonly object routing = new object();

    public Watcher(bool demo) {
        this.demo = demo;
        admin = new WindowsPrincipal(WindowsIdentity.GetCurrent()).IsInRole(WindowsBuiltInRole.Administrator);
        if (demo) { Demo(); return; }
        System.Net.NetworkInformation.NetworkChange.NetworkAddressChanged += delegate { wake.Set(); };
        new Thread(Loop) { IsBackground = true, Name = "watch" }.Start();
    }
    void Demo() {
        var r = new Random(4);
        var a = new Line { Id = "1", Name = "Кабель", Home = true, Down = 68.4, Up = 71.2, TestedAt = DateTime.Now, LinkBps = 100000000, RxNow = 31e6, TxNow = 1.2e6 };
        var b = new Line { Id = "2", Name = "Wi-Fi", Wifi = true, Ssid = "Мой Wi-Fi", Home = true, Down = 214, Up = 180, TestedAt = DateTime.Now, LinkBps = 866000000 };
        for (int i = 0; i < 20; i++) { a.Add(52 + r.NextDouble() * 4, true); b.Add(56 + r.NextDouble() * 9, true); }
        Lines.Add(a); Lines.Add(b); Active = a;
        int n = 0;  // a moving graph
        new Thread(delegate() { while (true) { n++; a.RxNow = (34 + 9 * Math.Sin(n / 5.0) + 7 * Math.Sin(n / 2.3) + r.NextDouble() * 5) * 1e6; a.TxNow = (3 + 1.5 * Math.Sin(n / 4.0) + r.NextDouble()) * 1e6; Thread.Sleep(1000); } }) { IsBackground = true }.Start();
    }

    void Loop() {
        while (!stop) {
            var t = Stopwatch.StartNew();
            try { Step(); } catch (Exception e) { Log.Write("error: " + e.Message); }
            wake.WaitOne((int)Math.Max(200, 3000 - t.ElapsedMilliseconds));
        }
    }
    void Step() {
        List<Line> now;
        Net.Refresh(work);  // may wait for a silent router, so not under the lock
        now = work.ToList();
        lock (Lines) { Lines.Clear(); Lines.AddRange(now); }
        // While a speed test fills the line, its answers say nothing.
        if (!Testing) {
            var ts = now.Select(l => { var th = new Thread(() => Net.Probe(l)) { IsBackground = true }; th.Start(); return th; }).ToList();
            foreach (var th in ts) th.Join();
        }
        string key = string.Join("|", now.Select(l => l.Id + l.Ip).OrderBy(x => x).ToArray());
        if (key != layout) {
            Log.Write("lines: " + (now.Count == 0 ? "none" : string.Join(", ", now.Select(l => l.Title + " #" + l.Index + (l.Home ? "" : " (другой интернет)")).ToArray())));
            layout = key;
            var keep = now.FirstOrDefault(l => l.Id == preferred) ?? now.FirstOrDefault(l => l == Active) ?? now.OrderBy(l => l.Home ? 0 : 1).ThenBy(l => l.Wifi ? 1 : 0).FirstOrDefault();
            if (keep != null && now.Count > 0) Route(now, keep);
            lastCompare = DateTime.MinValue;
        }
        int index = Net.ActiveIndex();
        Active = now.FirstOrDefault(l => l.Index == index) ?? now.FirstOrDefault();
        if (Active != null && manual != null && manual != Active.Id) manual = null;

        bool full = Fullscreen();
        if (Auto && !Testing && now.Count > 1) {
            string why;
            var to = Brain.Choose(now, Active, manual, DateTime.Now, lastSwitch, full, out why);
            if (to != null && to != Active) { manual = null; Switch(to, why); }
        }
        bool bad = Active == null || Active.State == Health.Down || Active.State == Health.Poor;
        // Wi-Fi is kept connected beside the cable, then a switch takes no time.
        if (Auto && !now.Any(l => l.Wifi) && (DateTime.Now - lastJoin).TotalSeconds > (bad ? 15 : 60)) JoinWifi(bad);
        // Once in a while the lines are compared, when nobody uses the internet.
        if (Auto && !Testing && !full && now.Count(l => l.Home && l.State == Health.Good) > 1
            && now.All(l => l.RxNow + l.TxNow < 1e6) && (DateTime.Now - lastCompare).TotalHours > 3) {
            lastCompare = DateTime.Now;
            Test(now.Where(l => l.Home).ToList());
        }
    }

    // powerOn: the switch of Wi-Fi in Windows is touched only when the internet is bad or by the button.
    public void JoinWifi(bool powerOn) {
        lastJoin = DateTime.Now;
        if (!Wlan.Present()) return;
        if (Wlan.RadioOn() != true) {
            if (!powerOn) return;
            bool ok = Wlan.TurnOn(); Log.Write("Wi-Fi on: " + ok);
            if (!ok) return;
            Thread.Sleep(1500); Wlan.Scan(); Thread.Sleep(3500);
        } else Wlan.Scan();
        string name = Wlan.Join();
        if (name != null) Log.Write("Wi-Fi joins " + name);
    }

    void Route(IList<Line> lines, Line to) {
        if (!admin) return;
        lock (routing) Net.Prefer(lines, to);
    }
    bool Switch(Line to, string why) {
        if (!admin) { Note = "Нет прав администратора"; return false; }
        List<Line> now; lock (Lines) now = Lines.ToList();
        try { Route(now, to); } catch (Exception e) { Note = "Не удалось переключить: " + e.Message; Log.Write(Note); return false; }
        Thread.Sleep(150);
        bool ok = Net.ActiveIndex() == to.Index;
        if (ok) { Active = to; preferred = to.Id; Settings.Set("line", to.Id); }
        lastSwitch = DateTime.Now;
        Note = ok ? DateTime.Now.ToString("HH:mm") + "  " + to.Title + (why == null ? "" : " — " + why) : "Windows не переключила линию";
        Log.Write("switch to " + to.Title + ", " + (why ?? "manual") + ", ok=" + ok);
        if (why != null && ok && Switched != null) Switched("Интернет теперь идёт через " + to.Title + "\n" + char.ToUpper(why[0]) + why.Substring(1));
        return ok;
    }

    // The button: the next line, or this very one.
    public void Manual(Line to) {
        if (demo) { Active = to ?? Lines.First(l => l != Active); Note = "Демо"; return; }
        List<Line> now; lock (Lines) now = Lines.ToList();
        if (to == null && now.Count > 1) to = now[(now.IndexOf(Active) + 1) % now.Count];
        if (to == null) {
            if (Joining) return;
            Joining = true; Note = "Ищу вторую линию…";
            try {
                JoinWifi(true);
                for (int i = 0; i < 24; i++) {
                    Thread.Sleep(500);
                    lock (Lines) to = Lines.FirstOrDefault(l => l != Active);
                    if (to != null) break;
                }
            } finally { Joining = false; }
            if (to == null) { Note = "Второй линии нет. Подключите Wi-Fi один раз, дальше само"; OpenWifi(); return; }
        }
        if (Switch(to, null)) manual = to.Id;
    }
    public static void OpenWifi() { try { Process.Start("explorer.exe", "ms-availablenetworks:"); } catch { } }

    int busy;
    const string NoSpeed = "Сайты замера не ответили, попробуйте позже";
    public void Test(List<Line> which) {
        if (demo || Interlocked.Exchange(ref busy, 1) == 1) return;
        Testing = true;
        if (Note == NoSpeed) Note = "";
        try {
            foreach (var l in which) {
                TestLine = l.Id; TestValue = 0; TestUp = false;
                bool ok = Net.Speed(l, (v, up) => { TestValue = v; TestUp = up; });
                Log.Write("speed " + l.Title + ": " + (ok ? l.Down.ToString("0.0") + " / " + l.Up.ToString("0.0") + " Mbit/s, ping " + l.Ping.ToString("0") + ", " + Net.LastSite : "failed"));
                if (!ok && l == Active) Note = NoSpeed;
            }
        } finally { Testing = false; TestLine = null; Interlocked.Exchange(ref busy, 0); }
    }
    public void SetAuto(bool on) { Auto = on; Settings.Set("auto", on ? "1" : "0"); if (on) manual = null; wake.Set(); }
    public void Close() { stop = true; if (admin && !demo) lock (routing) Net.Automatic(); }

    [DllImport("shell32.dll")] static extern int SHQueryUserNotificationState(out int s);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern int GetWindowThreadProcessId(IntPtr h, out int pid);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out Rect r);
    [DllImport("user32.dll")] static extern int GetSystemMetrics(int i);
    struct Rect { public int L, T, R, B; }
    public static int ShellState() { int s; return SHQueryUserNotificationState(out s) == 0 ? s : 0; }
    // A game in front. Live wallpapers fill the screen too, so the state that Windows reports is not enough.
    public static bool Fullscreen() {
        if (ShellState() == 3) return true;
        IntPtr h = GetForegroundWindow(); Rect r; int pid;
        if (h == IntPtr.Zero || !GetWindowRect(h, out r) || r.L > 0 || r.T > 0 || r.R < GetSystemMetrics(0) || r.B < GetSystemMetrics(1)) return false;
        GetWindowThreadProcessId(h, out pid);
        try { string n = Process.GetProcessById(pid).ProcessName.ToLowerInvariant(); return !new[] { "explorer", "vealo", "shellhost", "lockapp", "searchhost", "startmenuexperiencehost" }.Contains(n); } catch { return false; }
    }
}

static class Look {
    public static readonly Brush Text = B(0xFF, 0xFF, 0xFF, 0xFF), Dim = B(0xB0, 0xFF, 0xFF, 0xFF), Card = B(0x14, 0xFF, 0xFF, 0xFF), Over = B(0x26, 0xFF, 0xFF, 0xFF),
        Green = B(0xFF, 0x22, 0xD8, 0x5E), Main = B(0xFF, 0x00, 0x78, 0xD4), Yellow = B(0xFF, 0xFF, 0xC2, 0x3D), Red = B(0xFF, 0xFF, 0x5C, 0x5C), Blue = B(0xFF, 0x5A, 0xB8, 0xFF), Clear = B(1, 0, 0, 0),
        Glass = B(0x1A, 0, 0, 0);  // the blur of Windows and 10% black, like the menus and the panel of Windows
    public static Brush B(byte a, byte r, byte g, byte b) { var x = new SolidColorBrush(Color.FromArgb(a, r, g, b)); x.Freeze(); return x; }
    public static readonly FontFamily Icons = new FontFamily("Segoe Fluent Icons, Segoe MDL2 Assets");
    public static TextBlock T(string s, double size, Brush b, bool bold = false) {
        return new TextBlock { Text = s, FontSize = size, Foreground = b, FontWeight = bold ? FontWeights.SemiBold : FontWeights.Normal, TextTrimming = TextTrimming.CharacterEllipsis, VerticalAlignment = VerticalAlignment.Center };
    }
    public static TextBlock I(string s, double size, Brush b) { var t = T(s, size, b); t.FontFamily = Icons; return t; }
    public static Border Button(UIElement inside, Action click, Brush normal) {
        var b = new Border { Child = inside, Background = normal, CornerRadius = new CornerRadius(6), Padding = new Thickness(12, 9, 12, 9), Cursor = Cursors.Hand };
        b.MouseEnter += delegate { b.Opacity = 0.82; }; b.MouseLeave += delegate { b.Opacity = 1; };
        b.MouseLeftButtonUp += delegate { click(); };
        return b;
    }
    public static string Speed(double bps) { double m = bps / 1e6; return m >= 100 ? m.ToString("0") : m >= 0.05 ? m.ToString("0.0") : "0"; }
}

class Panel : Window {
    readonly Watcher net;
    readonly StackPanel list = new StackPanel();
    readonly TextBlock state = Look.T("", 12, Look.Dim), down = Look.T("0", 34, Look.Text, true), up = Look.T("0", 34, Look.Text, true),
        info = Look.T("", 12, Look.Dim), note = Look.T("", 12, Look.Dim), swap = Look.T("Переключить", 13, Look.Text, true), test = Look.T("Измерить", 13, Look.Text), tested = Look.T("", 13, Look.Text);
    readonly Ellipse dot = new Ellipse { Width = 8, Height = 8, Margin = new Thickness(0, 1, 7, 0) }, knob = new Ellipse { Width = 12, Height = 12, Margin = new Thickness(4, 0, 4, 0) };
    readonly Border track = new Border { Width = 40, Height = 20, CornerRadius = new CornerRadius(10), Cursor = Cursors.Hand };
    readonly Polyline rx = new Polyline { Stroke = Look.Green, StrokeThickness = 1.6, StrokeLineJoin = PenLineJoin.Round }, tx = new Polyline { Stroke = Look.Blue, StrokeThickness = 1.2, StrokeLineJoin = PenLineJoin.Round };
    readonly List<double> rxs = new List<double>(), txs = new List<double>();
    readonly DispatcherTimer timer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(1) };
    readonly DispatcherTimer outside = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(40) };
    DateTime hidden = DateTime.MinValue;
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] static extern void keybd_event(byte key, byte scan, uint flags, IntPtr extra);
    [DllImport("user32.dll")] static extern short GetAsyncKeyState(int key);
    [DllImport("user32.dll")] static extern bool GetCursorPos(out Pt p);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out Rc r);
    struct Pt { public int X, Y; } struct Rc { public int L, T, R, B; }
    // Windows lets only the program with the latest input come to the front; key 0 is no real key.
    void Front() {
        IntPtr h = new WindowInteropHelper(this).Handle;
        if (!SetForegroundWindow(h) || !IsActive) { keybd_event(0, 0, 2, IntPtr.Zero); SetForegroundWindow(h); }
        Activate();
    }
    // In case the focus was not given: a click elsewhere closes the window too. The taskbar is left to the network icon.
    bool ClickedOutside() {
        // Not zero: held now or pressed since the last look.
        int l = GetAsyncKeyState(1), k = GetAsyncKeyState(2);
        if (l == 0 && k == 0) return false;
        Pt p; Rc r; GetCursorPos(out p); GetWindowRect(sheet.Handle, out r);
        return p.Y < r.B && (p.X < r.L || p.X >= r.R || p.Y < r.T);
    }
    public bool Pinned;
    const double W = 356, GraphH = 44;

    public Panel(Watcher w) {
        net = w; Title = "SultanNetText"; ShowActivated = false; Width = W; SizeToContent = SizeToContent.Height;
        WindowStyle = WindowStyle.None; ResizeMode = ResizeMode.NoResize; ShowInTaskbar = false; Topmost = true;
        Background = Look.Clear; FontFamily = new FontFamily("Segoe UI Variable Text, Segoe UI"); UseLayoutRounding = true;
        WindowStartupLocation = WindowStartupLocation.Manual; Left = -3000; Top = -3000;
        var root = new StackPanel { Margin = new Thickness(16, 14, 16, 14) };

        var head = new DockPanel { Margin = new Thickness(0, 0, 0, 8) };
        var right = new StackPanel { Orientation = Orientation.Horizontal }; right.Children.Add(dot); right.Children.Add(state);
        DockPanel.SetDock(right, Dock.Right); head.Children.Add(right); head.Children.Add(Look.T("Интернет", 15, Look.Text, true));
        root.Children.Add(head);

        var nums = new Grid(); nums.ColumnDefinitions.Add(new ColumnDefinition()); nums.ColumnDefinitions.Add(new ColumnDefinition());
        nums.Children.Add(Number("\uE74B", Look.Green, down, "загрузка")); var n2 = Number("\uE74A", Look.Blue, up, "отдача"); Grid.SetColumn(n2, 1); nums.Children.Add(n2);
        root.Children.Add(nums);
        var graph = new Grid { Height = GraphH, ClipToBounds = true, Margin = new Thickness(0, 4, 0, 6) }; graph.Children.Add(rx); graph.Children.Add(tx);
        root.Children.Add(graph);
        root.Children.Add(info);

        var sp = new DockPanel { Margin = new Thickness(0, 10, 0, 10) };
        var tb = Look.Button(test, () => RunTest(true), Look.Card); DockPanel.SetDock(tb, Dock.Right); sp.Children.Add(tb);
        var st = new StackPanel { VerticalAlignment = VerticalAlignment.Center }; st.Children.Add(Look.T("Скорость интернета", 12, Look.Dim)); st.Children.Add(tested); sp.Children.Add(st);
        root.Children.Add(sp);
        root.Children.Add(list);

        var icon = Look.I("\uE8AB", 14, Look.Text); icon.Margin = new Thickness(0, 0, 9, 0);
        var row = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Center }; row.Children.Add(icon); row.Children.Add(swap);
        var b = Look.Button(row, () => Go(null), Look.Main); b.Margin = new Thickness(0, 4, 0, 10); root.Children.Add(b);

        var auto = new DockPanel(); track.Child = knob; track.MouseLeftButtonUp += delegate { net.SetAuto(!net.Auto); Draw(); };
        DockPanel.SetDock(track, Dock.Right); auto.Children.Add(track);
        auto.Children.Add(Look.T("Переключать автоматически", 13, Look.Text)); root.Children.Add(auto);
        note.TextWrapping = TextWrapping.Wrap; note.Margin = new Thickness(0, 6, 0, 0); root.Children.Add(note);

        var foot = new DockPanel { Margin = new Thickness(0, 10, 0, 0) };
        var set = Link("Параметры сети", () => OpenUri("ms-settings:network")); DockPanel.SetDock(set, Dock.Right); foot.Children.Add(set);
        var wifi = Link("Выбрать Wi-Fi", () => { HideNow(); Watcher.OpenWifi(); }); wifi.HorizontalAlignment = HorizontalAlignment.Left; foot.Children.Add(wifi);
        root.Children.Add(foot);
        Content = new Border { Child = root, Background = Look.Glass, CornerRadius = new CornerRadius(8) };

        timer.Tick += delegate { Tick(); };
        outside.Tick += delegate { if (!Pinned && (ClickedOutside() || (DateTime.Now - shown).TotalMilliseconds > 300 && WindowsFlyout())) HideNow(); };
        Deactivated += delegate { if (!Pinned) HideNow(); };
        KeyDown += (s, e) => { if (e.Key == Key.Escape) HideNow(); };
        Closing += (s, e) => { e.Cancel = true; HideNow(); };
    }
    static UIElement Number(string arrow, Brush c, TextBlock value, string under) {
        var s = new StackPanel(); var r = new StackPanel { Orientation = Orientation.Horizontal };
        var a = Look.I(arrow, 14, c); a.Margin = new Thickness(0, 8, 7, 0); var u = Look.T("Мбит/с", 12, Look.Dim); u.Margin = new Thickness(6, 14, 0, 0);
        r.Children.Add(a); r.Children.Add(value); r.Children.Add(u); s.Children.Add(r); s.Children.Add(Look.T("сейчас " + under, 12, Look.Dim));
        return s;
    }
    TextBlock Link(string s, Action a) {
        var t = Look.T(s, 12, Look.Dim); t.Cursor = Cursors.Hand; t.Background = Look.Clear; t.Padding = new Thickness(0, 3, 0, 3);
        t.MouseEnter += delegate { t.Foreground = Look.Text; }; t.MouseLeave += delegate { t.Foreground = Look.Dim; }; t.MouseLeftButtonUp += delegate { a(); };
        return t;
    }
    void OpenUri(string uri) { HideNow(); try { Process.Start("explorer.exe", uri); } catch { } }

    // Only one window above the clock at a time: the panel and the notifications of Windows go first.
    public void Toggle() {
        // The click that opens also takes the focus away and hides the window first.
        if (open || (DateTime.Now - hidden).TotalMilliseconds < 500) { if (!closing) HideNow(); return; }
        if (opening) return;
        if (!WindowsFlyout()) { Open(); return; }
        opening = true; int n = 0;
        var t = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(30) };
        t.Tick += delegate {
            if (WindowsFlyout() && n < 24) {
                // Escape closes it; from a page inside it (the list of Wi-Fi) it takes one more.
                // It can be open without being in front; then Escape would go to another program.
                IntPtr quick = Quick();
                if (quick != IntPtr.Zero && GetForegroundWindow() != quick) {
                    keybd_event(0xE8, 0, 0, IntPtr.Zero); keybd_event(0xE8, 0, 2, IntPtr.Zero);  // An unused key: allows the next call.
                    SetForegroundWindow(quick); n++; return;
                }
                if (n++ % 8 == 0 || n < 3) { keybd_event(0x1B, 0, 0, IntPtr.Zero); keybd_event(0x1B, 0, 2, IntPtr.Zero); }
                return;
            }
            t.Stop(); opening = false; Open();
        };
        t.Start();
    }
    bool opening;
    DateTime shown;
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern int GetWindowThreadProcessId(IntPtr h, out int pid);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindow(string cls, string title);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    // The quick settings while they are open.
    static IntPtr Quick() { var h = FindWindow("ControlCenterWindow", null); return h != IntPtr.Zero && IsWindowVisible(h) ? h : IntPtr.Zero; }
    static bool WindowsFlyout() {
        if (Quick() != IntPtr.Zero) return true;
        int pid; GetWindowThreadProcessId(GetForegroundWindow(), out pid);
        // Asked 25 times a second, so by the cheap way and only when another program is in front.
        if (pid != askedPid) {
            askedPid = pid; askedShell = false; IntPtr h = OpenProcess(0x1000, false, pid);
            if (h != IntPtr.Zero) {
                var s = new System.Text.StringBuilder(600); int n = s.Capacity;
                if (QueryFullProcessImageName(h, 0, s, ref n)) { string f = System.IO.Path.GetFileNameWithoutExtension(s.ToString()); askedShell = f == "ShellHost" || f == "ShellExperienceHost"; }
                CloseHandle(h);
            }
        }
        return askedShell;
    }
    static int askedPid; static bool askedShell;
    [DllImport("kernel32.dll")] static extern IntPtr OpenProcess(int access, bool inherit, int pid);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern bool QueryFullProcessImageName(IntPtr h, int flags, System.Text.StringBuilder s, ref int n);
    // The window with the text is always there, only cloaked: Windows keeps its picture ready, so opening waits for nothing.
    bool open, closing; public bool Shown { get { return open; } }
    public Sheet sheet;
    public void Prepare() {
        sheet = new Sheet(new WindowInteropHelper(this).Handle);
        sheet.Arrived += () => Dispatcher.BeginInvoke(new Action(delegate { if (open && !closing) StartWork(); }));
        sheet.Left += () => Dispatcher.BeginInvoke(new Action(Gone));
        Tick(); Stay();
    }
    void Stay() { sheet.Cloak(true); Show(); UpdateLayout(); Place(); }
    void Open() {
        rxs.Clear(); txs.Clear(); open = true; shown = DateTime.Now;
        Tick(); UpdateLayout(); Place();
        Front();  // First: taking the focus holds up the windows for a frame or two.
        if (closing) return;
        sheet.Slide(true, SystemParameters.ClientAreaAnimation); timer.Start(); ClickedOutside(); outside.Start();
    }
    void StartWork() {
        var a = net.Active;
        if (a != null && (DateTime.Now - a.TriedAt).TotalMinutes > 30) RunTest(false);
    }
    protected override void OnRenderSizeChanged(SizeChangedInfo i) { base.OnRenderSizeChanged(i); if (sheet != null) Place(); }
    void HideNow() {
        if (!open || closing) return;
        hidden = DateTime.Now; timer.Stop(); outside.Stop(); closing = true;
        sheet.Slide(false, SystemParameters.ClientAreaAnimation && !WindowsFlyout());
    }
    // Hiding gives the focus back to the program before; then the window waits cloaked again.
    void Gone() { if (!closing) return; Hide(); open = closing = false; Stay(); }
    [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int w, int hh, uint flags);
    void Place() {
        var m = PresentationSource.FromVisual(this).CompositionTarget.TransformToDevice; var a = SystemParameters.WorkArea;
        int floor = (int)Math.Round(a.Bottom * m.M22), wide = (int)Math.Round(ActualWidth * m.M11), high = (int)Math.Round(ActualHeight * m.M22), gap = (int)Math.Round(12 * m.M22);
        int x = (int)Math.Round((a.Right - ActualWidth - 12) * m.M11);
        SetWindowPos(new WindowInteropHelper(this).Handle, IntPtr.Zero, x, floor - high - gap, 0, 0, 0x15);
        sheet.Measure(x, floor, wide, high, gap);
    }
    // By itself only the home internet is measured: a phone's traffic may cost money.
    void RunTest(bool asked) {
        if (net.Testing) return;
        List<Line> l; lock (net.Lines) l = net.Lines.Where(x => asked || x.Home).OrderBy(x => x == net.Active ? 0 : 1).ToList();
        if (l.Count > 0) ThreadPool.QueueUserWorkItem(delegate { net.Test(l); });
        timer.Interval = TimeSpan.FromMilliseconds(400);
    }
    void Go(Line to) { ThreadPool.QueueUserWorkItem(delegate { net.Manual(to); Dispatcher.BeginInvoke(new Action(Draw)); }); }

    void Tick() {
        if (!net.Testing) timer.Interval = TimeSpan.FromSeconds(1);
        List<Line> lines; lock (net.Lines) lines = net.Lines.ToList();
        foreach (var l in lines) if (l.Nic != null) l.Count();
        var a = net.Active;
        rxs.Add(a == null ? 0 : a.RxNow); txs.Add(a == null ? 0 : a.TxNow);
        if (rxs.Count > 60) { rxs.RemoveAt(0); txs.RemoveAt(0); }
        Draw();
    }
    void Curve(Polyline p, List<double> v, double max) {
        double w = W - 32, step = w / 59;
        var c = new PointCollection();
        for (int i = 0; i < v.Count; i++) c.Add(new Point(w - (v.Count - 1 - i) * step, GraphH - 2 - v[i] / max * (GraphH - 5)));
        p.Points = c;
    }
    void Draw() {
        List<Line> lines; lock (net.Lines) lines = net.Lines.ToList();
        var a = net.Active;
        down.Text = Look.Speed(a == null ? 0 : a.RxNow); up.Text = Look.Speed(a == null ? 0 : a.TxNow);
        double max = Math.Max(1e6, Math.Max(rxs.DefaultIfEmpty(0).Max(), txs.DefaultIfEmpty(0).Max()));
        Curve(rx, rxs, max); Curve(tx, txs, max);
        var s = a == null ? Health.Down : a.State;
        state.Text = s == Health.Good ? "Работает хорошо" : s == Health.Poor ? "Плохая связь" : s == Health.Down ? "Нет интернета" : "Проверяю…";
        dot.Fill = Color(s);
        info.Text = a == null ? "Нет подключения" : a.Title + (a.Ping < 0 ? "" : "   ·   отклик " + a.Ping.ToString("0") + " мс   ·   потери " + a.Loss + "%");
        if (net.Testing) tested.Text = net.TestValue < 0.5 ? "Соединяюсь…" : "Измеряю: " + net.TestValue.ToString("0") + " Мбит/с " + (net.TestUp ? "↑" : "↓");
        else tested.Text = a == null || a.Down <= 0 ? "ещё не измерена" : a.Down.ToString("0") + " ↓   " + (a.Up > 0 ? a.Up.ToString("0") : "–") + " ↑  Мбит/с";
        test.Text = net.Testing ? "Идёт…" : "Измерить";
        list.Children.Clear();
        foreach (var l in lines) list.Children.Add(Row(l, l == a));
        swap.Text = net.Joining ? "Ищу Wi-Fi…" : lines.Count > 1 ? "Переключить на другую линию" : "Подключить вторую линию";
        track.Background = net.Auto ? Look.Main : Look.Over; knob.Fill = net.Auto ? Brushes.White : Look.Dim;
        knob.HorizontalAlignment = net.Auto ? HorizontalAlignment.Right : HorizontalAlignment.Left;
        note.Text = net.Note; note.Visibility = net.Note == "" ? Visibility.Collapsed : Visibility.Visible;
    }
    static Brush Color(Health h) { return h == Health.Good ? Look.Green : h == Health.Poor ? Look.Yellow : h == Health.Down ? Look.Red : Look.Dim; }
    UIElement Row(Line l, bool on) {
        var d = new DockPanel();
        var i = Look.I(l.Wifi ? "\uE701" : l.Home ? "\uE839" : "\uE8EA", 18, on ? Look.Green : Look.Dim); i.Margin = new Thickness(0, 0, 12, 0); d.Children.Add(i);
        var mark = Look.I(on ? "\uE73E" : "", 14, Look.Main); DockPanel.SetDock(mark, Dock.Right); d.Children.Add(mark);
        var t = new StackPanel(); t.Children.Add(Look.T(l.Title, 13, Look.Text, on));
        string sub = l.State == Health.Down ? "нет интернета" : l.Ping < 0 ? "проверяю…" : "отклик " + l.Ping.ToString("0") + " мс";
        if (l.Down > 0) sub += "  ·  " + l.Down.ToString("0") + " Мбит/с"; else if (l.LinkBps > 0) sub += "  ·  порт " + (l.LinkBps / 1000000) + " Мбит/с";
        t.Children.Add(Look.T(sub, 12, l.State == Health.Down ? Look.Red : Look.Dim)); d.Children.Add(t);
        var b = Look.Button(d, () => { if (!on) Go(l); }, on ? Look.Over : Look.Card); b.Margin = new Thickness(0, 0, 0, 6);
        return b;
    }
}

// Small message about an automatic switch. Never takes the focus.
class Toast : Window {
    public Toast(string s) {
        Title = "SultanNetToast"; Width = 320; SizeToContent = SizeToContent.Height; WindowStyle = WindowStyle.None; ResizeMode = ResizeMode.NoResize; ShowInTaskbar = false; Topmost = true;
        ShowActivated = false; Background = Look.Glass; FontFamily = new FontFamily("Segoe UI Variable Text, Segoe UI"); IsHitTestVisible = false;
        var t = Look.T(s, 13, Look.Text); t.TextWrapping = TextWrapping.Wrap; t.Margin = new Thickness(16, 12, 16, 13); Content = t;
        Left = -3000; Top = -3000;
        ContentRendered += delegate { var a = SystemParameters.WorkArea; Left = a.Right - ActualWidth - 12; Top = a.Bottom - ActualHeight - 12; };
        var timer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(5) }; timer.Tick += delegate { timer.Stop(); Close(); }; timer.Start();
    }
}

// The glass under the text. A plain window with a thread of its own, so nothing the program does can delay a frame.
// It can't be cut off, so it grows from the edge of the taskbar; while it moves it carries the picture of the text.
// The movement of Windows' quick settings, measured frame by frame: up in 250 ms, slowing down; back in 167 ms, speeding up.
class Sheet {
    delegate IntPtr Proc(IntPtr h, int m, IntPtr w, IntPtr l);
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)] struct Class { public int Style; public Proc Proc; public int A, B; public IntPtr Instance, Icon, Cursor, Brush; public string Menu, Name; }
    [StructLayout(LayoutKind.Sequential)] struct Msg { public IntPtr H; public int M; public IntPtr W, L; public int T, X, Y; }
    [StructLayout(LayoutKind.Sequential)] struct Rc { public int L, T, R, B; }
    [StructLayout(LayoutKind.Sequential)] struct Thumb { public int Flags; public Rc To, From; public byte Opacity; public int Visible, ClientOnly; }
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern short RegisterClass(ref Class c);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr CreateWindowEx(int ex, string cls, string title, uint style, int x, int y, int w, int h, IntPtr owner, IntPtr menu, IntPtr inst, IntPtr p);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr DefWindowProc(IntPtr h, int m, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] static extern int GetMessage(out Msg m, IntPtr h, int a, int b);
    [DllImport("user32.dll")] static extern bool PeekMessage(out Msg m, IntPtr h, int a, int b, int remove);
    [DllImport("user32.dll")] static extern IntPtr DispatchMessage(ref Msg m);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, int m, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int w, int hh, uint flags);
    [DllImport("dwmapi.dll")] static extern int DwmFlush();
    [DllImport("dwmapi.dll")] static extern int DwmRegisterThumbnail(IntPtr to, IntPtr from, out IntPtr thumb);
    [DllImport("dwmapi.dll")] static extern int DwmUnregisterThumbnail(IntPtr thumb);
    [DllImport("dwmapi.dll")] static extern int DwmUpdateThumbnailProperties(IntPtr thumb, ref Thumb p);
    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int a, ref int v, int size);

    const int Move = 0x8001, Fit = 0x8002;
    public IntPtr Handle;
    public event Action Arrived, Left;
    public Func<int, bool> Message;  // The messages of the taskbar come to this window.
    readonly IntPtr text; readonly Proc proc; readonly object key = new object();
    int x, floor, wide, high, gap;  // under key
    IntPtr picture; bool moving, up, still = true; double from, now; readonly Stopwatch clock = new Stopwatch();

    public Sheet(IntPtr text) {
        this.text = text; proc = Window; var ready = new ManualResetEvent(false);
        var t = new Thread(delegate() {
            var c = new Class { Proc = proc, Name = "SultanNetGlass" }; RegisterClass(ref c);
            // topmost, tool window, never active, no bitmap of its own: a new size costs nothing
            Handle = CreateWindowEx(0x08 | 0x80 | 0x08000000 | 0x00200000, c.Name, "SultanNetPanel", 0x80000000, -3000, 0, 10, 10, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero);
            Glass.Dress(Handle, 3, 2); ready.Set(); Loop();
        }) { IsBackground = true, Priority = ThreadPriority.Highest };
        t.Start(); ready.WaitOne();
    }
    public void Cloak(bool on) { int v = on ? 1 : 0; DwmSetWindowAttribute(text, 13, ref v, 4); }
    public void Measure(int x, int floor, int wide, int high, int gap) {
        lock (key) { if (this.x == x && this.floor == floor && this.wide == wide && this.high == high && this.gap == gap) return; this.x = x; this.floor = floor; this.wide = wide; this.high = high; this.gap = gap; }
        PostMessage(Handle, Fit, IntPtr.Zero, IntPtr.Zero);
    }
    public void Slide(bool up, bool animate) { PostMessage(Handle, Move, (IntPtr)(up ? 1 : 0), (IntPtr)(animate ? 1 : 0)); }

    void Loop() {
        Msg m;
        while (true) {
            if (moving) { while (PeekMessage(out m, IntPtr.Zero, 0, 0, 1)) DispatchMessage(ref m); if (moving) { DwmFlush(); Step(); } }
            else { if (GetMessage(out m, IntPtr.Zero, 0, 0) <= 0) return; DispatchMessage(ref m); }
        }
    }
    IntPtr Window(IntPtr h, int m, IntPtr w, IntPtr l) {
        if (m == Move) { Begin(w != IntPtr.Zero, l != IntPtr.Zero); return IntPtr.Zero; }
        if (m == Fit) { if (picture != IntPtr.Zero) Picture(); else if (!still) Put(1, true); return IntPtr.Zero; }
        if (m == 0x21) return (IntPtr)3;  // a click does not make it active
        if (Message != null && Message(m)) return IntPtr.Zero;
        return DefWindowProc(h, m, w, l);
    }
    void Begin(bool rise, bool animate) {
        if (!animate) { if (rise) End(); else Off(); return; }
        if (picture == IntPtr.Zero) {
            if (DwmRegisterThumbnail(Handle, text, out picture) != 0) { picture = IntPtr.Zero; if (rise) End(); else Off(); return; }
            Picture(); if (!rise) { Put(1, false); Cloak(true); }
        }
        // Appearing costs Windows a longer frame; it passes before the movement, with one line of the window.
        if (rise && still) { Put(0, true); DwmFlush(); DwmFlush(); }
        up = rise; from = now; moving = true; clock.Restart();
    }
    // The whole picture at once; the window itself shows as much of it as fits.
    void Picture() {
        Rc r; lock (key) r = new Rc { R = wide, B = high };
        var p = new Thumb { Flags = 0x1F, To = r, From = r, Opacity = 255, Visible = 1, ClientOnly = 1 }; DwmUpdateThumbnailProperties(picture, ref p);
    }
    void Step() {
        double t = clock.Elapsed.TotalMilliseconds / (up ? 250 : 167);
        if (t >= 1) { if (up) End(); else Off(); return; }
        Put(up ? from + (1 - from) * Ease(t) : from * Ease(1 - t), false);
    }
    // The curve cubic-bezier(0,0,0,1): x = q^3. Turned around, it speeds up.
    static double Ease(double x) { if (x <= 0) return 0; if (x >= 1) return 1; double q = Math.Pow(x, 1.0 / 3); return 3 * q * q * (1 - q) + q * q * q; }
    // part = how much of the way from the taskbar to its place.
    void Put(double part, bool order) {
        lock (key) {
            int y = Math.Min(floor - 1, floor - (int)Math.Round((high + gap) * part));
            SetWindowPos(Handle, text, x, y, wide, Math.Min(high, floor - y), still || order ? 0x50u : 0x14u);
        }
        still = false; now = part;
    }
    void End() { moving = false; Put(1, true); Cloak(false); Drop(); if (Arrived != null) Arrived(); }
    void Off() { moving = false; Cloak(true); SetWindowPos(Handle, IntPtr.Zero, 0, 0, 0, 0, 0x97); Drop(); still = true; now = 0; if (Left != null) Left(); }
    void Drop() { if (picture != IntPtr.Zero) DwmUnregisterThumbnail(picture); picture = IntPtr.Zero; }
}

static class Glass {
    [StructLayout(LayoutKind.Sequential)] struct Accent { public int State, Flags; public uint Color; public int Animation; }
    [StructLayout(LayoutKind.Sequential)] struct Data { public int Attribute; public IntPtr Pointer; public int Size; }
    [DllImport("user32.dll")] static extern int SetWindowCompositionAttribute(IntPtr h, ref Data d);
    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int a, ref int v, int size);
    [DllImport("user32.dll")] static extern int GetWindowLong(IntPtr h, int i);
    [DllImport("user32.dll")] static extern int SetWindowLong(IntPtr h, int i, int v);
    [StructLayout(LayoutKind.Sequential)] struct Blur { public int Flags, Enable; public IntPtr Region; public int Max; }
    [DllImport("dwmapi.dll")] static extern int DwmEnableBlurBehindWindow(IntPtr h, ref Blur b);
    [DllImport("gdi32.dll")] static extern IntPtr CreateRectRgn(int l, int t, int r, int b);
    [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr o);
    // The window with the text: see-through, over the glass window.
    public static IntPtr Pair(Panel p) {
        IntPtr h = Apply(p, false, 0, 1);
        // An empty blur region: Windows keeps the transparency of the picture and adds nothing.
        var b = new Blur { Flags = 3, Enable = 1, Region = CreateRectRgn(0, 0, -1, -1) };
        DwmEnableBlurBehindWindow(h, ref b); DeleteObject(b.Region);
        return h;
    }
    public static IntPtr Apply(Window w, bool passive, int state = 3, int corner = 2) {
        IntPtr h = new WindowInteropHelper(w).EnsureHandle();
        HwndSource.FromHwnd(h).CompositionTarget.BackgroundColor = Colors.Transparent;
        SetWindowLong(h, -20, GetWindowLong(h, -20) | 0x80 | (passive ? 0x08000000 : 0));  // tool window, not in Alt+Tab
        Dress(h, state, corner); return h;
    }
    public static void Dress(IntPtr h, int state, int corner) {
        int v = corner; DwmSetWindowAttribute(h, 33, ref v, 4);  // round corners
        v = 1; DwmSetWindowAttribute(h, 20, ref v, 4);      // dark border
        var a = new Accent { State = state, Flags = 0, Color = 0 };
        IntPtr p = Marshal.AllocHGlobal(16); Marshal.StructureToPtr(a, p, false);
        var d = new Data { Attribute = 19, Pointer = p, Size = 16 }; SetWindowCompositionAttribute(h, ref d); Marshal.FreeHGlobal(p);
    }
}

static class Program {
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindow(string c, string t);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int RegisterWindowMessage(string s);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, int m, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] static extern bool ChangeWindowMessageFilterEx(IntPtr h, int m, int action, IntPtr p);
    [DllImport("user32.dll")] static extern bool AllowSetForegroundWindow(int pid);

    [STAThread]
    static int Main(string[] args) {
        if (args.Contains("--selftest")) return SelfTest.Run();
        if (args.Contains("--speed")) return SpeedSites();
        if (args.Contains("--check")) return Check();
        if (args.Contains("--probe")) {  // --probe pause-ms count
            var ls = new List<Line>(); Net.Refresh(ls); int gap = int.Parse(args[1]), n = int.Parse(args[2]);
            for (int i = 0; i < n; i++) { foreach (var l in ls) Net.Probe(l); Thread.Sleep(gap); }
            File.WriteAllText(System.IO.Path.Combine(Settings.Dir, "probe" + gap + ".txt"), string.Join("\r\n", ls.Select(l => l.Title + " " + l.Loss + "%: " + string.Join(" ", l.Samples.Select(x => x.ToString("0")).ToArray())).ToArray()));
            return 0;
        }
        if (args.Contains("--reset")) { Net.Automatic(); return 0; }  // for uninstalling
        bool demo = args.Contains("--demo");
        int msg = RegisterWindowMessage("SultanNetToggle"), quit = RegisterWindowMessage("SultanNetQuit");
        bool first; var one = new Mutex(true, demo ? "SultanNetDemo" : "SultanNet", out first);
        if (args.Contains("--quit") || !first) {
            AllowSetForegroundWindow(-1);
            PostMessage(FindWindow(null, "SultanNetPanel"), args.Contains("--quit") ? quit : msg, IntPtr.Zero, IntPtr.Zero);
            return 0;
        }
        var app = new Application { ShutdownMode = ShutdownMode.OnExplicitShutdown };
        app.DispatcherUnhandledException += (s, e) => { Log.Write("window: " + e.Exception.Message); e.Handled = true; };
        var w = new Watcher(demo); var panel = new Panel(w) { Pinned = demo };
        Glass.Pair(panel); panel.Prepare(); IntPtr h = panel.sheet.Handle;
        panel.sheet.Message = m => {
            if (m != msg && m != quit) return false;
            app.Dispatcher.BeginInvoke(DispatcherPriority.Send, new Action(delegate { if (m == msg) panel.Toggle(); else app.Shutdown(); })); return true;
        };
        // The taskbar runs with fewer rights than this program and may send just these two messages.
        ChangeWindowMessageFilterEx(h, msg, 1, IntPtr.Zero); ChangeWindowMessageFilterEx(h, quit, 1, IntPtr.Zero);
        w.Switched += s => app.Dispatcher.BeginInvoke(new Action(delegate { if (Watcher.Fullscreen() || panel.Shown) return; var t = new Toast(s); Glass.Apply(t, true); t.Show(); }));
        app.SessionEnding += delegate { w.Close(); };
        if (demo || args.Contains("--show")) app.Dispatcher.BeginInvoke(new Action(panel.Toggle), DispatcherPriority.ApplicationIdle);
        if (!demo) Log.Write("start");
        app.Run();
        w.Close(); if (!demo) Log.Write("stop");
        GC.KeepAlive(one);
        return 0;
    }

    // Measures with every site alone; changes nothing.
    static int SpeedSites() {
        var lines = new List<Line>(); Net.Refresh(lines); var o = new System.Text.StringBuilder(); int good = 0;
        foreach (var l in lines) foreach (var s in Net.Sites) {
            try { s.Ip = Dns.GetHostAddresses(s.Host).First(a => a.AddressFamily == System.Net.Sockets.AddressFamily.InterNetwork); } catch { o.AppendLine(s.Host + " no address"); continue; }
            bool no; double v = Net.Run(l, s, false, 4000, null, out no);
            o.AppendLine(l.Title + " " + s.Host + " down " + v.ToString("0.0") + (no ? " refused" : ""));
            if (v > 0 && !no) good++;
        }
        File.WriteAllText(System.IO.Path.Combine(Settings.Dir, "speed.txt"), o.ToString());
        return good > 0 ? 0 : 1;
    }
    // Prints what it sees, changes nothing.
    static int Check() {
        var lines = new List<Line>(); Net.Refresh(lines);
        for (int i = 0; i < 20; i++) { foreach (var l in lines) Net.Probe(l); Thread.Sleep(1000); }
        var o = new System.Text.StringBuilder();
        foreach (var l in lines) {
            bool ok = Net.Speed(l, null);
            o.AppendLine(l.Title + " #" + l.Index + " " + l.Ip + " home=" + l.Home + " state=" + l.State + " ping=" + l.Ping.ToString("0.0") + " loss=" + l.Loss + " speed=" + ok + " " + l.Down.ToString("0.0") + "/" + l.Up.ToString("0.0"));
        }
        o.AppendLine("active=" + Net.ActiveIndex() + " wlan=" + Wlan.Present() + " radio=" + Wlan.RadioOn() + " ssid=" + Wlan.Ssid() + " shell=" + Watcher.ShellState() + " fullscreen=" + Watcher.Fullscreen());
        File.WriteAllText(System.IO.Path.Combine(Settings.Dir, "check.txt"), o.ToString());
        return 0;
    }
}

static class SelfTest {
    static int bad, all; static readonly System.Text.StringBuilder o = new System.Text.StringBuilder();
    static Line L(string id, bool wifi, bool home, double ping, int lost, double speed, DateTime now) {
        var l = new Line { Id = id, Name = id, Wifi = wifi, Home = home, Down = speed, GoodSince = now.AddMinutes(-5) };
        for (int i = 0; i < 20; i++) l.Add(i < lost ? -1 : ping, true);
        return l;
    }
    static void Is(string name, bool ok) { all++; if (!ok) bad++; o.AppendLine((ok ? "ok   " : "FAIL ") + name); }
    public static int Run() {
        var now = DateTime.Now; string why; var old = now.AddHours(-1);
        Func<Line, Line, string, DateTime, bool, Line> go = (a, b, man, last, full) => Brain.Choose(new[] { a, b }, a, man, now, last, full, out why);
        Line c = L("cable", false, true, 50, 0, 68, now), w = L("wifi", true, true, 55, 0, 70, now);
        Is("equal lines: stay", go(c, w, null, old, false) == c);
        Is("faster Wi-Fi: switch", go(c, L("wifi", true, true, 55, 0, 200, now), null, old, false) != c);
        Is("faster Wi-Fi in a game: stay", go(c, L("wifi", true, true, 55, 0, 200, now), null, old, true) == c);
        Is("faster but slow answers: stay", go(c, L("wifi", true, true, 90, 0, 200, now), null, old, false) == c);
        Is("faster but manual: stay", go(c, L("wifi", true, true, 55, 0, 200, now), "cable", old, false) == c);
        Is("faster phone: stay", go(c, L("phone", true, false, 55, 0, 200, now), null, old, false) == c);
        var dead = L("cable", false, true, 50, 0, 68, now); for (int i = 0; i < 2; i++) dead.Add(-1, false);
        Is("two misses: stay", go(dead, w, null, old, false) == dead);
        dead.Add(-1, false);
        Is("dead: switch", go(dead, w, null, old, false) == w);
        Is("dead, manual, in a game: switch", go(dead, w, "cable", old, true) == w);
        Is("dead, switched 5 s ago: wait", go(dead, w, null, now.AddSeconds(-5), false) == dead);
        var dead2 = L("wifi", true, true, 50, 0, 0, now); for (int i = 0; i < 3; i++) dead2.Add(-1, false);
        Is("both dead: stay", go(dead, dead2, null, old, false) == dead);
        var poor = L("cable", false, true, 50, 6, 68, now);
        Is("30% lost: switch", go(poor, w, null, old, false) == w);
        Is("poor, switched 30 s ago: wait", go(poor, w, null, now.AddSeconds(-30), false) == poor);
        Is("both poor: stay", go(poor, L("wifi", true, true, 50, 6, 0, now), null, old, false) == poor);
        poor.RxNow = 60e6;
        Is("poor because of own download: stay", go(poor, w, null, old, false) == poor);
        var ph = L("phone", true, false, 60, 0, 30, now);
        Is("phone, home works again: back", go(ph, c, null, old, false) == c);
        var fresh = L("cable", false, true, 50, 0, 68, now); fresh.GoodSince = now.AddSeconds(-20);
        Is("home works for 20 s only: wait", go(ph, fresh, null, old, false) == ph);
        Is("Wi-Fi, cable works again: back", go(w, c, null, old, false) == c);
        var fast = L("wifi", true, true, 55, 0, 200, now);
        Is("fast Wi-Fi, cable works: stay", go(fast, c, null, old, false) == fast);
        // No ping-pong: whatever it chose, an hour later it stays there.
        Is("no ping-pong", go(c, fast, null, old, false) == fast && go(fast, c, null, old, false) == fast);
        o.AppendLine((all - bad) + " of " + all);
        File.WriteAllText(System.IO.Path.Combine(Settings.Dir, "selftest.txt"), o.ToString());
        return bad;
    }
}
}
