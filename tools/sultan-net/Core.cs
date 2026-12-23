// Copyright (C) 2026 Sultan. GNU General Public License v3.0, see LICENSE.
// Sultan Net: lines (adapters), checks, the choice of the best line.
// Ideas from MIT projects: backzso/netswitch-tray (metric through IP Helper, probe bound to the
// adapter's own address), w1zardz/windows-ethernet-first, Ehco/windows-wifi-failover.
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Security;
using System.Net.Sockets;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

namespace SultanNet {

public enum Health { Unknown, Good, Poor, Down }

public class Line {
    public string Id, Name, Ssid, Gateway;
    public bool Wifi, Home;          // Home: same router as the cable, no paid mobile traffic
    public int Index;
    public IPAddress Ip;
    public long LinkBps;
    public NetworkInterface Nic;
    public double RxNow, TxNow;      // bit/s
    public double Down, Up;          // Mbit/s of the last speed test, 0 = not tested
    public DateTime TestedAt = DateTime.MinValue, TriedAt = DateTime.MinValue, GoodSince = DateTime.MaxValue;
    public int Fails, Probes, Blocked;
    public bool Echo;                // answers to ping have come over this line
    public readonly List<double> Samples = new List<double>();  // ms, -1 = lost
    long lastRx = -1, lastTx; Stopwatch clock = Stopwatch.StartNew();

    public string Title { get { return Wifi ? (string.IsNullOrEmpty(Ssid) ? "Wi-Fi" : "Wi-Fi · " + Ssid) : Name; } }

    public void Add(double ms, bool anyAnswer) {
        lock (Samples) {
            Samples.Add(ms);
            if (Samples.Count > 20) Samples.RemoveAt(0);
        }
        Fails = anyAnswer ? 0 : Fails + 1;
    }
    public double Ping { get { lock (Samples) {
        var a = Samples.Where(x => x >= 0).OrderBy(x => x).ToList();
        return a.Count == 0 ? -1 : a[a.Count / 2]; } } }
    public int Loss { get { lock (Samples) return Samples.Count == 0 ? 0 : Samples.Count(x => x < 0) * 100 / Samples.Count; } }
    public Health State { get {
        int n; lock (Samples) n = Samples.Count;
        if (Fails >= 3) return Health.Down;
        if (n < 3) return Health.Unknown;
        if (n >= 8 && (Loss >= 20 || Ping > 250)) return Health.Poor;
        return Health.Good; } }

    public void Count() {
        try {
            var s = Nic.GetIPStatistics();
            double t = clock.Elapsed.TotalSeconds; clock.Restart();
            if (lastRx >= 0 && t > 0.05) {
                RxNow = Math.Max(0, (s.BytesReceived - lastRx) * 8 / t);
                TxNow = Math.Max(0, (s.BytesSent - lastTx) * 8 / t);
            }
            lastRx = s.BytesReceived; lastTx = s.BytesSent;
        } catch { }
    }
}

// Which line to use. No system calls here, so that --selftest can check every rule.
public static class Brain {
    public static Line Choose(IList<Line> lines, Line active, string manual, DateTime now, DateTime lastSwitch, bool fullscreen, out string why) {
        why = null;
        if (lines.Count == 0) return null;
        double since = (now - lastSwitch).TotalSeconds;
        if (active == null) { why = "старт"; return Best(lines, null) ?? lines[0]; }
        var others = lines.Where(l => l != active).ToList();
        var best = Best(others, null);
        if (active.State == Health.Down) {
            if (best == null || since < 10) return active;
            why = "нет интернета"; return best;
        }
        // A line that is full of the user's own download is slow to answer, that is no fault.
        bool loaded = active.RxNow + active.TxNow > 15e6;
        if (active.State == Health.Poor && !loaded) {
            if (best == null || best.State != Health.Good || since < 60) return active;
            why = "плохая связь"; return best;
        }
        if (active.Id == manual || active.State != Health.Good) return active;
        foreach (var l in others.Where(x => x.Home && x.State == Health.Good && (now - x.GoodSince).TotalSeconds >= 60)) {
            // Back from the phone to the home internet.
            if (!active.Home && since >= 60) { why = "домашний интернет снова работает"; return l; }
            if (fullscreen || loaded) continue;
            bool calm = l.Ping <= active.Ping + 15 && l.Loss <= active.Loss;
            bool tested = l.Down > 0 && active.Down > 0;
            if (tested && calm && since >= 600 && l.Down >= active.Down * 1.3) { why = "быстрее"; return l; }
            // Back to the cable, unless Wi-Fi was measured to be clearly faster.
            if (!l.Wifi && active.Wifi && since >= 60 && calm && !(tested && active.Down >= l.Down * 1.3)) { why = "кабель снова работает"; return l; }
        }
        return active;
    }
    static Line Best(IList<Line> lines, Line none) {
        return lines.Where(l => l.State == Health.Good || l.State == Health.Poor)
            .OrderBy(l => l.State == Health.Good ? 0 : 1).ThenBy(l => l.Home ? 0 : 1)
            .ThenByDescending(l => l.Down).ThenBy(l => l.Wifi ? 1 : 0).FirstOrDefault();
    }
}

public static class Net {
    static readonly string[] Virtual = { "virtual", "hyper-v", "vethernet", "vmware", "tap-", "tap ", "wireguard", "wintun", "vpn", "loopback", "bluetooth", "miniport", "npcap" };

    public static void Refresh(List<Line> lines) {
        var seen = new List<string>();
        foreach (var n in NetworkInterface.GetAllNetworkInterfaces()) {
            try {
                bool wifi = n.NetworkInterfaceType == NetworkInterfaceType.Wireless80211;
                if (!wifi && n.NetworkInterfaceType != NetworkInterfaceType.Ethernet && n.NetworkInterfaceType != NetworkInterfaceType.GigabitEthernet) continue;
                if (n.OperationalStatus != OperationalStatus.Up) continue;
                string text = (n.Description + " " + n.Name).ToLowerInvariant();
                if (Virtual.Any(v => text.Contains(v))) continue;
                var p = n.GetIPProperties();
                var gw = p.GatewayAddresses.Select(g => g.Address).FirstOrDefault(a => a.AddressFamily == AddressFamily.InterNetwork && !a.Equals(IPAddress.Any));
                var ip = p.UnicastAddresses.Select(u => u.Address).FirstOrDefault(a => a.AddressFamily == AddressFamily.InterNetwork && !a.ToString().StartsWith("169.254."));
                if (gw == null || ip == null) continue;
                var l = lines.FirstOrDefault(x => x.Id == n.Id);
                if (l != null && !l.Ip.Equals(ip)) { lines.Remove(l); l = null; }  // another network: old results don't count
                if (l == null) { l = new Line { Id = n.Id }; lines.Add(l); }
                l.Nic = n; l.Ip = ip; l.Gateway = gw.ToString(); l.Wifi = wifi; l.LinkBps = n.Speed;
                l.Index = p.GetIPv4Properties().Index;
                bool usb = text.Contains("rndis") || text.Contains("ncm") || text.Contains("apple mobile");
                l.Name = usb ? "Телефон по USB" : wifi ? "Wi-Fi" : "Кабель";
                if (!wifi) l.Home = !usb;
                seen.Add(n.Id);
            } catch (NetworkInformationException) { }
        }
        lines.RemoveAll(l => !seen.Contains(l.Id));
        foreach (var w in lines.Where(l => l.Wifi)) {
            w.Ssid = Wlan.Ssid();
            // The router's Wi-Fi and its LAN side have the same address of the gateway and nearly the same MAC.
            string mac = Mac(w.Gateway, w.Ip);
            var cable = lines.FirstOrDefault(l => !l.Wifi && l.Home);
            if (cable != null && mac != null) {
                string c = Mac(cable.Gateway, cable.Ip);
                if (c != null) { w.Home = c == mac; if (w.Home) Settings.Set("home", mac); }
            } else if (mac != null) w.Home = Settings.Get("home", "") == mac;
        }
        foreach (var l in lines) {
            if (l.State != Health.Good) l.GoodSince = DateTime.MaxValue;
            else if (l.GoodSince == DateTime.MaxValue) l.GoodSince = DateTime.Now;
        }
    }

    [DllImport("iphlpapi.dll")] static extern int SendARP(uint dst, uint src, byte[] mac, ref int len);
    static readonly Dictionary<string, string> macs = new Dictionary<string, string>();
    static string Mac(string gateway, IPAddress from) {
        string key = gateway + from, r;
        if (macs.TryGetValue(key, out r)) return r;
        var b = new byte[6]; int n = 6;
        if (SendARP(BitConverter.ToUInt32(IPAddress.Parse(gateway).GetAddressBytes(), 0), BitConverter.ToUInt32(from.GetAddressBytes(), 0), b, ref n) != 0) return null;
        return macs[key] = BitConverter.ToString(b, 0, n);
    }

    static readonly string[] Targets = { "1.1.1.1", "8.8.8.8", "77.88.8.8" };
    static double Connect(IPAddress from, string to, int timeout) {
        using (var s = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp)) {
            try {
                s.Bind(new IPEndPoint(from, 0));
                var t = Stopwatch.StartNew();
                var ar = s.BeginConnect(new IPEndPoint(IPAddress.Parse(to), 443), null, null);
                if (!ar.AsyncWaitHandle.WaitOne(timeout)) return -1;
                s.EndConnect(ar);
                double ms = t.Elapsed.TotalMilliseconds;
                s.Shutdown(SocketShutdown.Both); s.Close(1);  // politely: after a reset the next connection fails
                return ms;
            } catch { return -1; }
        }
    }
    [DllImport("iphlpapi.dll")] static extern IntPtr IcmpCreateFile();
    [DllImport("iphlpapi.dll")] static extern bool IcmpCloseHandle(IntPtr h);
    [DllImport("iphlpapi.dll")] static extern int IcmpSendEcho2Ex(IntPtr h, IntPtr ev, IntPtr apc, IntPtr ctx, uint from, uint to, byte[] data, short size, IntPtr opt, byte[] reply, int replySize, int timeout);
    // Ping from the line's own address; -1 = no answer.
    static double Ping(IPAddress from, string to, int timeout) {
        IntPtr h = IcmpCreateFile();
        if (h == new IntPtr(-1)) return -1;
        try {
            var reply = new byte[256]; var t = Stopwatch.StartNew();
            int n = IcmpSendEcho2Ex(h, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero, BitConverter.ToUInt32(from.GetAddressBytes(), 0), BitConverter.ToUInt32(IPAddress.Parse(to).GetAddressBytes(), 0), new byte[32], 32, IntPtr.Zero, reply, reply.Length, timeout);
            double ms = t.Elapsed.TotalMilliseconds;
            return n > 0 && BitConverter.ToInt32(reply, 4) == 0 ? ms : -1;  // ICMP_ECHO_REPLY: address, status
        } finally { IcmpCloseHandle(h); }
    }
    static double AnyConnect(Line l) {
        foreach (var t in Targets) { double ms = Connect(l.Ip, t, 900); if (ms >= 0) return ms; }
        return -1;
    }
    // Ping counts the losses. The big servers ignore every n-th ping when they come often, so they are asked
    // in turn, and a loss needs a second one that misses too. Connections show whether the internet really
    // works, for providers that only let ping through.
    public static void Probe(Line l) {
        int n = l.Probes++;
        if (n % 5 == 0 || l.Blocked > 0) {
            if (AnyConnect(l) >= 0) l.Blocked = 0;
            else if (++l.Blocked >= 2) { l.Add(-1, false); return; }
        }
        double ms;
        if (l.Echo || n < 5 || n % 20 == 0) {
            ms = Ping(l.Ip, Targets[n % 3], 900);
            if (ms >= 0) { l.Echo = true; l.Add(ms, true); return; }
            double a = Ping(l.Ip, Targets[(n + 1) % 3], 900), b = Ping(l.Ip, Targets[(n + 2) % 3], 900);
            if (a >= 0 || b >= 0) {
                l.Echo = true;
                if (a < 0 || b < 0) l.Add(-1, true);
                l.Add(a, true); l.Add(b, true);
                return;
            }
        }
        ms = AnyConnect(l);
        l.Add(l.Echo ? -1 : ms, ms >= 0);  // a line without any ping is judged by its connections
    }

    // Speed of one line alone: several connections from its own address.
    // Public test files. Cloudflare refuses for up to an hour after many tests, then the next one is asked.
    public class Site {
        public int Most = 4;  // connections at once
        public string Host, Down, Up; public IPAddress Ip; public DateTime Rest = DateTime.MinValue;
    }
    public static readonly Site[] Sites = {
        new Site { Host = "speed.cloudflare.com", Down = "/__down?bytes=25000000", Up = "/__up" },
        new Site { Host = "proof.ovh.net", Down = "/files/100Mb.dat", Most = 3 },
        new Site { Host = "fsn1-speed.hetzner.com", Down = "/100MB.bin", Most = 2 } };
    static bool Find(Site s) {
        // The name is asked over the active line; when that one is dead, the last address still serves the other line.
        try { s.Ip = Dns.GetHostAddresses(s.Host).First(a => a.AddressFamily == AddressFamily.InterNetwork); } catch { }
        return s.Ip != null;
    }
    public static bool Speed(Line l, Action<double, bool> progress) {
        l.TriedAt = DateTime.Now;
        double down = 0, partial = 0; bool refused;
        // The ones that refused lately come last instead of never.
        foreach (var s in Sites.OrderBy(x => x.Rest > DateTime.Now ? 1 : 0).ToList()) {
            if (!Find(s)) continue;
            double v = Run(l, s, false, l.Home ? 4000 : 2000, progress, out refused);
            if (refused) { s.Rest = DateTime.Now.AddHours(1); Log.Write("speed: " + s.Host + " refuses"); }
            // Some connections were refused: the rest shows less than the line can do.
            if (refused || v <= 0) { partial = Math.Max(partial, v); continue; }
            down = v; LastSite = s.Host; break;
        }
        if (down <= 0) down = partial;
        if (down <= 0) return false;
        double up = 0;
        foreach (var s in Sites.Where(x => x.Up != null)) if (Find(s)) {
            up = Run(l, s, true, l.Home ? 3000 : 1500, progress, out refused);
            if (refused) up = 0;
        }
        l.Down = down; if (up > 0) l.Up = up;  // an older value is better than none
        l.TestedAt = DateTime.Now;
        return true;
    }
    public static string LastSite = "";
    public static double Run(Line l, Site site, bool up, int ms, Action<double, bool> progress, out bool refused) {
        long total = 0; bool stop = false; int ready = 0, no = 0;
        var socks = new List<Socket>();
        var threads = new List<Thread>();
        for (int i = 0; i < (up ? 3 : site.Most); i++) {
            var th = new Thread(delegate() {
                var buf = new byte[65536];
                try {
                    while (!stop) using (var s = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp)) {
                        lock (socks) socks.Add(s);
                        s.ReceiveTimeout = s.SendTimeout = 5000;
                        s.Bind(new IPEndPoint(l.Ip, 0));
                        s.Connect(site.Ip, 443);
                        using (var ssl = new SslStream(new NetworkStream(s))) {
                            ssl.AuthenticateAsClient(site.Host, null, System.Security.Authentication.SslProtocols.Tls12, false);
                            const int size = 25000000;
                            string head = up
                                ? "POST " + site.Up + " HTTP/1.1\r\nHost: " + site.Host + "\r\nContent-Type: application/octet-stream\r\nContent-Length: " + size + "\r\nConnection: close\r\n\r\n"
                                : "GET " + site.Down + " HTTP/1.1\r\nHost: " + site.Host + "\r\nConnection: close\r\n\r\n";
                            var h = Encoding.ASCII.GetBytes(head);
                            ssl.Write(h, 0, h.Length);
                            if (up) {
                                Interlocked.Increment(ref ready);
                                for (int sent = 0; sent < size && !stop; sent += 16384) { ssl.Write(buf, 0, 16384); Interlocked.Add(ref total, 16384); }
                            } else {
                                int n = ssl.Read(buf, 0, buf.Length);
                                if (n < 12 || Encoding.ASCII.GetString(buf, 9, 3) != "200") { Interlocked.Increment(ref no); return; }
                                Interlocked.Increment(ref ready);
                                do Interlocked.Add(ref total, n); while (!stop && (n = ssl.Read(buf, 0, buf.Length)) > 0);
                            }
                        }
                    }
                } catch { if (up && !stop) Interlocked.Increment(ref no); }  // thrown out in the middle of sending
            });
            th.IsBackground = true; th.Start(); threads.Add(th);
        }
        var c = Stopwatch.StartNew();
        while (Volatile.Read(ref ready) == 0 && c.ElapsedMilliseconds < 5000 && threads.Any(t => t.IsAlive)) Thread.Sleep(20);
        double result = 0;
        if (Volatile.Read(ref ready) > 0) {
            Thread.Sleep(700);  // the start is always slow
            long b0 = Interlocked.Read(ref total); c.Restart();
            while (c.ElapsedMilliseconds < ms && threads.Any(t => t.IsAlive)) {
                Thread.Sleep(200);
                result = (Interlocked.Read(ref total) - b0) * 8 / c.Elapsed.TotalSeconds / 1e6;
                if (progress != null) progress(result, up);
            }
        }
        stop = true;
        lock (socks) foreach (var s in socks) try { s.Close(); } catch { }
        foreach (var t in threads) t.Join(500);
        refused = Volatile.Read(ref no) > 0;
        return result;
    }

    [DllImport("iphlpapi.dll")] static extern int GetBestInterface(uint dst, out uint index);
    public static int ActiveIndex() { uint i; return GetBestInterface(0x01010101, out i) == 0 ? (int)i : -1; }

    // The preferred line gets a low metric, the others a high one. Both stay connected.
    public static void Prefer(IList<Line> lines, Line to) {
        foreach (var l in lines) Metric.Set(l.Index, lines.Count < 2 ? 0u : l == to ? 5u : 500u);
        Settings.Set("touched", string.Join(",", lines.Select(l => l.Index.ToString()).ToArray()));
    }
    public static void Automatic() {
        foreach (var n in NetworkInterface.GetAllNetworkInterfaces()) try {
            string text = (n.Description + " " + n.Name).ToLowerInvariant();
            if (Virtual.Any(v => text.Contains(v))) continue;
            if (n.NetworkInterfaceType == NetworkInterfaceType.Wireless80211 || n.NetworkInterfaceType == NetworkInterfaceType.Ethernet)
                Metric.Set(n.GetIPProperties().GetIPv4Properties().Index, 0);
        } catch { }
    }
}

public static class Metric {
    [StructLayout(LayoutKind.Sequential)] struct Row {  // MIB_IPINTERFACE_ROW
        public ushort Family; public ulong Luid; public uint Index, MaxReassembly; public ulong Identifier; public uint MinRouter, MaxRouter;
        public byte Advertising, Forwarding, WeakSend, WeakReceive, Automatic, Unreachability, Managed, Other, AdvertiseDefault;
        public int Discovery; public uint Dad, BaseReachable, Retransmit, PathMtu; public int LinkLocal; public uint LinkLocalTimeout;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 16)] public uint[] Zones;
        public uint SitePrefix, Metric, Mtu; public byte Connected, Wake, Neighbor, Router; public uint Reachable; public byte TxOffload, RxOffload, NoDefault;
    }
    [DllImport("iphlpapi.dll")] static extern void InitializeIpInterfaceEntry(ref Row r);
    [DllImport("iphlpapi.dll")] static extern int GetIpInterfaceEntry(ref Row r);
    [DllImport("iphlpapi.dll")] static extern int SetIpInterfaceEntry(ref Row r);
    public static void Set(int index, uint metric) {  // 0 = Windows decides
        foreach (ushort family in new ushort[] { 2, 23 }) {
            var r = new Row { Zones = new uint[16] };
            InitializeIpInterfaceEntry(ref r);
            r.Family = family; r.Luid = 0; r.Index = (uint)index;
            if (GetIpInterfaceEntry(ref r) != 0) continue;
            if (metric == 0 ? r.Automatic != 0 : r.Automatic == 0 && r.Metric == metric) continue;
            if (family == 2) r.SitePrefix = 0;
            r.Automatic = (byte)(metric == 0 ? 1 : 0);
            if (metric != 0) r.Metric = metric;
            int e = SetIpInterfaceEntry(ref r);
            if (e != 0 && family == 2) throw new Win32Exception(e);
        }
    }
}

// Wi-Fi: only networks that are already saved in Windows are ever joined.
public static class Wlan {
    [DllImport("wlanapi.dll")] static extern int WlanOpenHandle(uint v, IntPtr r, out uint nv, out IntPtr h);
    [DllImport("wlanapi.dll")] static extern int WlanCloseHandle(IntPtr h, IntPtr r);
    [DllImport("wlanapi.dll")] static extern int WlanEnumInterfaces(IntPtr h, IntPtr r, out IntPtr list);
    [DllImport("wlanapi.dll")] static extern int WlanQueryInterface(IntPtr h, ref Guid g, int op, IntPtr r, out int size, out IntPtr data, IntPtr type);
    [DllImport("wlanapi.dll")] static extern int WlanGetAvailableNetworkList(IntPtr h, ref Guid g, uint flags, IntPtr r, out IntPtr list);
    [DllImport("wlanapi.dll")] static extern int WlanScan(IntPtr h, ref Guid g, IntPtr ssid, IntPtr ie, IntPtr r);
    [DllImport("wlanapi.dll")] static extern int WlanConnect(IntPtr h, ref Guid g, ref Params p, IntPtr r);
    [DllImport("wlanapi.dll")] static extern void WlanFreeMemory(IntPtr p);
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)] struct Params { public int Mode; public string Profile; public IntPtr Ssid, Bssids; public int BssType; public uint Flags; }

    static T With<T>(Func<IntPtr, Guid, T> f) {
        uint v; IntPtr h, list;
        if (WlanOpenHandle(2, IntPtr.Zero, out v, out h) != 0) return default(T);
        try {
            if (WlanEnumInterfaces(h, IntPtr.Zero, out list) != 0) return default(T);
            try {
                if (Marshal.ReadInt32(list) == 0) return default(T);
                return f(h, (Guid)Marshal.PtrToStructure(list + 8, typeof(Guid)));
            } finally { WlanFreeMemory(list); }
        } finally { WlanCloseHandle(h, IntPtr.Zero); }
    }
    public static bool Present() { return With((h, g) => true); }
    public static string Ssid() {
        return With<string>((h, g) => {
            int size; IntPtr d;
            if (WlanQueryInterface(h, ref g, 7, IntPtr.Zero, out size, out d, IntPtr.Zero) != 0) return null;
            try {  // WLAN_CONNECTION_ATTRIBUTES: state, mode, profile[256], ssid length, ssid
                int n = Marshal.ReadInt32(d, 520);
                var b = new byte[Math.Max(0, Math.Min(32, n))]; Marshal.Copy(d + 524, b, 0, b.Length);
                return Encoding.UTF8.GetString(b);
            } finally { WlanFreeMemory(d); }
        });
    }
    public static void Scan() { With((h, g) => WlanScan(h, ref g, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero)); }
    // Joins the strongest saved network. Returns its name, null when none is near.
    public static string Join() {
        return With<string>((h, g) => {
            IntPtr list;
            if (WlanGetAvailableNetworkList(h, ref g, 0, IntPtr.Zero, out list) != 0) return null;
            string best = null; int signal = -1;
            try {
                int count = Marshal.ReadInt32(list);
                for (int i = 0; i < count; i++) {  // WLAN_AVAILABLE_NETWORK, 628 bytes
                    IntPtr p = list + 8 + i * 628;
                    string profile = Marshal.PtrToStringUni(p);
                    bool can = Marshal.ReadInt32(p, 556) != 0; int q = Marshal.ReadInt32(p, 604); int flags = Marshal.ReadInt32(p, 620);
                    if ((flags & 1) != 0) return profile;  // connected already
                    if (can && (flags & 2) != 0 && profile != "" && q > signal) { best = profile; signal = q; }
                }
            } finally { WlanFreeMemory(list); }
            if (best == null) return null;
            var a = new Params { Mode = 0, Profile = best, BssType = 1 };
            return WlanConnect(h, ref g, ref a, IntPtr.Zero) == 0 ? best : null;
        });
    }
    public static bool? RadioOn() {
        var r = FindRadio();
        return r == null ? (bool?)null : r.State == Windows.Devices.Radios.RadioState.On;
    }
    static Windows.Devices.Radios.Radio FindRadio() {
        try {
            var op = Windows.Devices.Radios.Radio.GetRadiosAsync();
            for (int i = 0; i < 100 && (int)op.Status == 0; i++) Thread.Sleep(20);
            if ((int)op.Status != 1) return null;
            foreach (var r in op.GetResults()) if (r.Kind == Windows.Devices.Radios.RadioKind.WiFi) return r;
        } catch (Exception e) { Log.Write("radio: " + e.Message); }
        return null;
    }
    public static bool TurnOn() {
        var r = FindRadio();
        if (r == null) return false;
        if (r.State == Windows.Devices.Radios.RadioState.On) return true;
        var op = r.SetStateAsync(Windows.Devices.Radios.RadioState.On);
        for (int i = 0; i < 250 && (int)op.Status == 0; i++) Thread.Sleep(20);
        return (int)op.Status == 1 && op.GetResults() == Windows.Devices.Radios.RadioAccessStatus.Allowed;
    }
}

public static class Settings {
    public static readonly string Dir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Sultan Net");
    static readonly Dictionary<string, string> all = new Dictionary<string, string>();
    static Settings() {
        try { Directory.CreateDirectory(Dir); foreach (var s in File.ReadAllLines(Path.Combine(Dir, "settings.txt"))) { int i = s.IndexOf('='); if (i > 0) all[s.Substring(0, i)] = s.Substring(i + 1); } } catch { }
    }
    public static string Get(string k, string def) { lock (all) { string v; return all.TryGetValue(k, out v) ? v : def; } }
    public static void Set(string k, string v) {
        lock (all) {
            string old; if (all.TryGetValue(k, out old) && old == v) return;
            all[k] = v;
            try { File.WriteAllLines(Path.Combine(Dir, "settings.txt"), all.Select(p => p.Key + "=" + p.Value).ToArray()); } catch { }
        }
    }
}
public static class Log {
    static readonly object gate = new object();
    public static void Write(string s) {
        lock (gate) try {
            string f = Path.Combine(Settings.Dir, "log.txt");
            if (File.Exists(f) && new FileInfo(f).Length > 300000) File.Delete(f);
            File.AppendAllText(f, DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss ") + s + "\r\n", Encoding.UTF8);
        } catch { }
    }
}
}
