// "Цвета Telegram": picks the colors for the Windhawk mod "Telegram Acrylic [Sultan]".
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;
[assembly: AssemblyTitle("Цвета Telegram")]
[assembly: AssemblyVersion("1.0.0.0")]

class Item { public string Key, Name; public Color Usual; public Button Swatch, Undo; }

class ColorsForm : Form {
    static readonly string FilePath = Path.Combine(Environment.GetEnvironmentVariable("USERPROFILE"), "telegram-colors-sultan.ini");
    const int UsualBack = 71;
    static readonly Color Back = Color.FromArgb(24, 28, 34), Panel = Color.FromArgb(38, 44, 53), Line = Color.FromArgb(80, 90, 104);
    readonly Dictionary<string, Color> picked = new Dictionary<string, Color>();
    readonly List<Item> items = new List<Item>();
    // Both show how see-through something is, in percent.
    readonly TrackBar back = new TrackBar(), messages = new TrackBar();
    readonly Label backText = new Label(), messagesText = new Label();
    readonly ToolTip tip = new ToolTip();
    bool loading;

    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int a, ref int v, int s);
    [DllImport("user32.dll")] static extern bool SetProcessDPIAware();

    static Color Hex(string s) { return Color.FromArgb(255, Color.FromArgb(Convert.ToInt32(s, 16))); }

    ColorsForm() {
        Text = "Цвета Telegram"; BackColor = Back; ForeColor = Color.White;
        Font = new Font("Segoe UI", 10f); AutoScaleMode = AutoScaleMode.Dpi; AutoScaleDimensions = new SizeF(96, 96);
        FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; StartPosition = FormStartPosition.CenterScreen;
        Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        int y = 14;
        Add("Готовые наборы", 16, y, 300, true); y += 28;
        string[,] sets = { { "Обычный", "" }, { "Зелёный", "2FBF71" }, { "Фиолетовый", "9B6BFF" }, { "Розовый", "FF5FA2" }, { "Красный", "F0484E" }, { "Золотой", "E8A93A" } };
        for (int i = 0; i < 6; i++) {
            string c = sets[i, 1];
            var b = Flat(sets[i, 0], 16 + i % 3 * 136, y + i / 3 * 38, 130, 32);
            if (c != "") b.ForeColor = Lighter(Hex(c), 0.35);
            b.Click += delegate { Preset(c); };
        }
        y += 76;
        var clear = Flat("Прозрачный", 16, y, 402, 32);
        clear.Click += delegate { picked.Clear(); Slide(90, 80); };
        y += 48;
        Add("Цвета: нажмите на цвет, чтобы поменять", 16, y, 400, true); y += 28;
        string[] rows = {
            "text|Буквы|E6ECF2", "link|Имена и ссылки (синие)|76B0E3", "typed|Текст, который вы пишете|E6ECF2", "cursor|Палочка курсора|FFFFFF",
            "folder|Значки папок слева|86A3BD", "counter|Счётчики сообщений|3B73A3", "reply|Кнопка «Ответить»|3B73A3",
            "own|Мои сообщения и открытый чат|2B5278", "incoming|Чужие сообщения|182533", "field|Поле «Сообщение»|2B5278", "tint|Оттенок прозрачного фона|000000" };
        foreach (string row in rows) {
            string[] p = row.Split('|');
            var it = new Item { Key = p[0], Name = p[1], Usual = Hex(p[2]) };
            Add(it.Name, 16, y + 5, 262, false);
            it.Swatch = Flat("", 284, y, 84, 28); it.Undo = Flat("↺", 376, y, 34, 28);
            it.Swatch.AccessibleName = it.Name; it.Undo.AccessibleName = "Вернуть: " + it.Name;
            tip.SetToolTip(it.Undo, "Вернуть обычный цвет");
            it.Swatch.Click += delegate { Choose(it); };
            it.Undo.Click += delegate { picked.Remove(it.Key); Save(); };
            items.Add(it); y += 34;
        }
        y += 8;
        foreach (var pair in new[] { Tuple.Create(backText, back, "Прозрачность фона"), Tuple.Create(messagesText, messages, "Прозрачность сообщений") }) {
            pair.Item1.SetBounds(16, y, 402, 22); Controls.Add(pair.Item1); y += 24;
            var b = pair.Item2; b.AutoSize = false; b.SetBounds(10, y, 414, 30); b.Maximum = 100; b.TickStyle = TickStyle.None; b.LargeChange = 10; b.AccessibleName = pair.Item3;
            b.ValueChanged += delegate { if (!loading) Save(); };
            Controls.Add(b); y += 36;
        }
        y += 4;
        var all = Flat("Вернуть всё как было", 16, y, 402, 34);
        all.Click += delegate { picked.Clear(); Slide(UsualBack, 0); };
        y += 44;
        var note = Add("Цвета сразу меняются в Telegram и запоминаются.", 16, y, 394, false); note.ForeColor = Color.FromArgb(160, 170, 182);
        ClientSize = new Size(434, y + 32);
        ReadFile(); Show2();
    }
    protected override void OnHandleCreated(EventArgs e) { base.OnHandleCreated(e); int v = 1; DwmSetWindowAttribute(Handle, 20, ref v, 4); }

    Label Add(string s, int x, int y, int w, bool head) {
        var l = new Label { Text = s, UseMnemonic = false }; l.SetBounds(x, y, w, 22);
        if (head) l.Font = new Font("Segoe UI Semibold", 10f);
        Controls.Add(l); return l;
    }
    Button Flat(string s, int x, int y, int w, int h) {
        var b = new Button { Text = s, FlatStyle = FlatStyle.Flat, BackColor = Panel, ForeColor = Color.White };
        b.FlatAppearance.BorderColor = Line; b.SetBounds(x, y, w, h); Controls.Add(b); return b;
    }
    static Color Mix(Color a, Color b, double k) {
        return Color.FromArgb((int)(a.R + (b.R - a.R) * k), (int)(a.G + (b.G - a.G) * k), (int)(a.B + (b.B - a.B) * k));
    }
    static Color Lighter(Color c, double k) { return Mix(c, Color.White, k); }

    void Slide(int b, int m) { loading = true; back.Value = b; messages.Value = m; loading = false; Save(); }
    void Preset(string hex) {
        picked.Clear();
        if (hex == "") { Slide(UsualBack, 0); return; }
        else {
            Color c = Hex(hex);
            picked["link"] = Lighter(c, 0.35); picked["typed"] = Lighter(c, 0.35); picked["folder"] = Lighter(c, 0.15);
            picked["counter"] = Mix(c, Color.Black, 0.2); picked["reply"] = Mix(c, Color.Black, 0.2);
            picked["field"] = Mix(c, Color.FromArgb(20, 24, 32), 0.62);
            picked["own"] = Mix(c, Color.FromArgb(20, 24, 32), 0.62); picked["incoming"] = Mix(c, Color.FromArgb(20, 24, 32), 0.88);
        }
        Save();
    }
    void Choose(Item it) {
        using (var d = new ColorDialog { FullOpen = true, AnyColor = true, Color = Current(it) }) {
            // The usual colors of this window, ready to be picked again.
            d.CustomColors = items.Select(i => ColorTranslator.ToOle(Current(i))).ToArray();
            if (d.ShowDialog(this) == DialogResult.OK) { picked[it.Key] = d.Color; Save(); }
        }
    }
    Color Current(Item it) { Color c; return picked.TryGetValue(it.Key, out c) ? c : it.Usual; }
    void Show2() {
        foreach (var it in items) {
            Color c = Current(it);
            it.Swatch.BackColor = c; it.Swatch.FlatAppearance.MouseOverBackColor = Lighter(c, 0.12);
            it.Undo.Enabled = picked.ContainsKey(it.Key); it.Undo.ForeColor = it.Undo.Enabled ? Color.White : Line;
        }
        backText.Text = "Прозрачность фона: " + back.Value + "%";
        messagesText.Text = "Прозрачность сообщений: " + messages.Value + "%";
    }
    void ReadFile() {
        loading = true; back.Value = UsualBack; messages.Value = 0;
        try {
            foreach (string line in File.ReadAllLines(FilePath)) {
                int i = line.IndexOf('='); if (i < 0) continue;
                string k = line.Substring(0, i), v = line.Substring(i + 1); int n;
                if (k == "darkness") { if (int.TryParse(v, out n)) back.Value = 100 - (int)Math.Round(Math.Max(0, Math.Min(255, n)) / 2.55); }
                else if (k == "messages") { if (int.TryParse(v, out n)) messages.Value = 100 - Math.Max(0, Math.Min(100, n)); }
                else if (items.Any(x => x.Key == k)) try { picked[k] = Hex(v); } catch (FormatException) { }
            }
        } catch (IOException) { }
        loading = false;
    }
    void Save() {
        var lines = picked.Select(p => string.Format("{0}={1:X2}{2:X2}{3:X2}", p.Key, p.Value.R, p.Value.G, p.Value.B)).ToList();
        if (back.Value != UsualBack) lines.Add("darkness=" + (int)Math.Round((100 - back.Value) * 2.55));
        if (messages.Value != 0) lines.Add("messages=" + (100 - messages.Value));
        try { File.WriteAllLines(FilePath, lines.ToArray()); }
        catch (Exception e) { MessageBox.Show(this, "Не удалось сохранить цвета:\n" + e.Message, Text); return; }
        EventWaitHandle h;
        if (EventWaitHandle.TryOpenExisting("Local\\TelegramColorsSultan", out h)) { h.Set(); h.Dispose(); }
        Show2();
    }
    [STAThread] static void Main() {
        bool first; using (new Mutex(true, "Local\\TelegramColorsSultanWindow", out first)) {
            if (!first) return;
            SetProcessDPIAware(); Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new ColorsForm());
        }
    }
}
