using System;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Threading;

namespace HexDeck
{
    internal sealed partial class MainWindow : Window
    {
        uint value;
        BitSelection selection;
        BrushMode mode;
        bool syncing;
        ThemePalette theme = ThemePalette.All[0];
        Canvas page, strip;
        TextBox hex, dec;
        TextBlock status;
        Border settings, marquee, track, knob;
        bool rotate;
        const int MarginTrim = 36;
        Border[] cells = new Border[32], modes = new Border[4];
        TextBlock[] digits = new TextBlock[8];
        DispatcherTimer timer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(2) };
        static readonly string pref =
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "HexDeck",
                         "theme.txt");
        Brush bg, panel, line, fg, muted, accent, off, hover;
        void Notify(string msg)
        {
            status.Text = msg;
            timer.Stop();
            timer.Start();
        }

        void Copy(string s)
        {
            try
            {
                Clipboard.SetText(s);
                Notify("已复制  " + s);
            }
            catch (System.Runtime.InteropServices.ExternalException)
            {
                Notify("剪贴板忙，请重试");
            }
        }

        TextBox Input(int x, bool isHex)
        {
            Box(x, 55, 692, 159, panel, line);
            Caption(isHex ? "十六进制" : "十进制", x + 22, 61, isHex ? 90 : 70, 42, 19, fg);
            Caption(isHex ? "HEX" : "DEC", x + (isHex ? 116 : 96), 62, 42, 42, 16, muted, "Consolas");
            var frame = Box(x + 28, 108, 636, 85, bg, line);
            if (isHex)
                Caption("0x", x + 46, 108, 60, 85, 49, accent, "Consolas");
            var t =
                Put(new TextBox { Background = Brushes.Transparent, Foreground = fg,
                                  BorderThickness = new Thickness(0), FontSize = 49,
                                  FontFamily = new FontFamily("Consolas"), FontWeight = FontWeights.Bold,
                                  VerticalContentAlignment = VerticalAlignment.Center, CaretBrush = accent,
                                  SelectionBrush = accent, MaxLength = 32, AllowDrop = false },
                    x + (isHex ? 104 : 46), 110, isHex ? 490 : 549, 81);
            InputMethod.SetIsInputMethodEnabled(t, false);
            t.GotKeyboardFocus += delegate
            {
                frame.BorderBrush = accent;
            };
            t.LostKeyboardFocus += delegate
            {
                frame.BorderBrush = line;
                Refresh();
            };
            t.PreviewKeyDown += (o, e) =>
            {
                if (e.Key == Key.Enter || e.Key == Key.Escape)
                {
                    page.Focus();
                    e.Handled = true;
                }
            };
            t.TextChanged += delegate
            {
                if (syncing)
                    return;
                uint n;
                if (!BitOperations.TryParse(t.Text, isHex, out n))
                {
                    frame.BorderBrush = Brushes.IndianRed;
                    Notify(isHex ? "请输入 1 到 8 位十六进制数" : "请输入 0 到 4294967295 之间的整数");
                    return;
                }
                status.Text = "";
                frame.BorderBrush = accent;
                value = n;
                Refresh(t);
            };
            MakeButton("\uE8C8", x + 598, 125, 50, 50,
                       () => Copy(isHex ? value.ToString("X8") : value.ToString()), true, "Segoe MDL2 Assets")
                .ToolTip = "复制";
            return t;
        }

        void Refresh(TextBox active = null)
        {
            syncing = true;
            string hx = value.ToString("X8");
            if (hex != active)
                hex.Text = hx;
            if (dec != active)
                dec.Text = value.ToString();
            syncing = false;
            for (int i = 0; i < 8; i++)
                digits[i].Text = hx[i].ToString();
            for (int i = 0; i < 32; i++)
            {
                bool on = (value & (1u << i)) != 0;
                var b = cells[i];
                b.Background = on ? accent : off;
                var t = (TextBlock)b.Child;
                t.Text = on ? "1" : "0";
                t.Foreground = on ? theme.OnAccent : fg;
                bool selected = selection != null && (selection.Mask & (1u << i)) != 0;
                b.BorderBrush = selected ? fg : (on ? accent : line);
                b.BorderThickness = new Thickness(selected ? 3 : 1);
            }
        }

        void Track(Point point)
        {
            if (selection == null)
                return;
            uint previous = selection.Mask;
            selection.Move(point);
            if (!selection.Dragging)
                return;
            Rect bounds = selection.Bounds;
            marquee.Visibility = Visibility.Visible;
            Canvas.SetLeft(marquee, bounds.Left);
            Canvas.SetTop(marquee, bounds.Top);
            marquee.Width = Math.Max(1, bounds.Width);
            marquee.Height = Math.Max(1, bounds.Height);
            if (previous == selection.Mask)
                return;
            value = selection.Preview;
            Refresh();
        }

        void Finish(bool cancel)
        {
            if (selection == null)
                return;
            var gesture = selection;
            selection = null;
            value = cancel ? gesture.Original : gesture.Result;
            marquee.Visibility = Visibility.Collapsed;
            strip.ReleaseMouseCapture();
            Refresh();
            if (!cancel && gesture.CopiedText != null)
                Copy(gesture.CopiedText);
        }

        void Bits()
        {
            strip = Put(new Canvas { Background = Brushes.Transparent }, 84, 342, 1352, 48);
            for (int i = 0; i < 32; i++)
            {
                Rect bounds = BitLayout.Cell(i);
                int x = (int)bounds.X - 48;
                Caption(i.ToString(), x + 84, 306, 34, 32, 18, muted, "Consolas");
                var cell = cells[i] =
                    Box(x, bounds.Y - 342, bounds.Width, bounds.Height, off, line, 6, strip);
                cell.Child = Text("", 23, fg, "Consolas");
                cell.Cursor = Cursors.Hand;
                if (i % 4 == 3)
                {
                    Box(x + 84, 401, 151, 1, line, line, 0);
                    var d = digits[(31 - i) / 4] = Text("", 19, fg, "Consolas");
                    Put(new Border { Child = d }, x + 84, 406, 151, 33);
                }
            }
            marquee = Box(0, 0, 0, 48, theme.Selection, accent, 1);
            Panel.SetZIndex(marquee, 10);
            marquee.IsHitTestVisible = false;
            marquee.Visibility = Visibility.Collapsed;
            strip.ClipToBounds = true;
            strip.MouseMove += (o, e) =>
            { Track(e.GetPosition(page)); };
            strip.MouseLeftButtonUp += (o, e) =>
            {
                if (selection != null)
                {
                    Track(e.GetPosition(page));
                    Finish(false);
                }
            };
            strip.LostMouseCapture += delegate
            {
                Finish(true);
            };
        }

        void SetTheme(ThemePalette palette)
        {
            theme = palette;
            Build();
            try
            {
                Directory.CreateDirectory(Path.GetDirectoryName(pref));
                File.WriteAllText(pref, theme.Id);
            }
            catch (IOException)
            {
                Notify("无法保存主题");
            }
            catch (UnauthorizedAccessException)
            {
                Notify("无法保存主题");
            }
        }

        void Build()
        {
            bg = theme.Background;
            panel = theme.Panel;
            line = theme.Line;
            fg = theme.Foreground;
            muted = theme.Muted;
            accent = theme.Accent;
            off = theme.Off;
            hover = theme.Hover;
            Background = Brushes.Transparent;
            page = new Canvas { Width = 1448, Height = 471, Background = bg, Focusable = true };
            page.Clip = new RectangleGeometry(new Rect(0, 0, 1448, 471), 24, 24);
            Content = new Viewbox { Child = page, Stretch = Stretch.Uniform };
            page.MouseLeftButtonDown += (o, e) =>
            {
                if (e.Handled)
                    return;
                page.Focus();
                var p = e.GetPosition(page);
                if (p.Y < 43)
                {
                    DragMove();
                    return;
                }
                if (BitLayout.Panel.Contains(p) && strip.CaptureMouse())
                {
                    selection = new BitSelection(p, value, mode);
                    e.Handled = true;
                }
            };
            Caption("Hex Deck", 48, 0, 106, 41, 20, fg, "Segoe UI");
            MakeButton("\uE713", 1372, 1, 42, 38,
                       () => settings.Visibility =
                           settings.IsVisible ? Visibility.Collapsed : Visibility.Visible,
                       true, "Segoe MDL2 Assets", iconSize: 17)
                .ToolTip = "设置";
            MakeButton("\uE8BB", 1422, 1, 42, 38, Close, true, "Segoe MDL2 Assets", iconSize: 17).ToolTip =
                "关闭";
            Box(56, 41, 1408, 1, line, line, 0);
            hex = Input(56, true);
            dec = Input(772, false);
            Rect area = BitLayout.Panel;
            Box(area.X + MarginTrim, area.Y, area.Width, area.Height, panel, line);
            Caption("二进制", 78, 250, 80, 42, 22, fg);
            Caption("BIN", 158, 251, 42, 42, 18, muted, "Consolas");
            status = Put(Text("", 17, accent), 300, 1, 920, 38);
            Bits();
            BuildToolbar();
            BuildSettings();
            Refresh();
        }

        void BuildSettings()
        {
            int rows = (ThemePalette.All.Length + 1) / 2;
            settings = Box(1104, 42, 360, 62 + rows * 58, panel, line);
            settings.MouseLeftButtonDown += (sender, e) => e.Handled = true;
            var menu = new Canvas();
            settings.Child = menu;
            Caption("主题", 14, 6, 52, 36, 18, fg, "Microsoft YaHei UI", menu);
            for (int i = 0; i < ThemePalette.All.Length; i++)
            {
                var choice = ThemePalette.All[i];
                bool active = choice == theme;
                var tile = Box(16 + i % 2 * 168, 46 + i / 2 * 58, 158, 48,
                               choice.Background, active ? accent : line, 8, menu);
                tile.Cursor = Cursors.Hand;
                tile.BorderThickness = new Thickness(active ? 2 : 1);
                var preview = new Canvas();
                tile.Child = preview;
                Box(12, 11, 22, 22, choice.Accent, choice.Accent, 5, preview);
                Box(37, 11, 22, 22, choice.Off, choice.Line, 5, preview);
                Caption(choice.Name, 66, 0, 55, 44, 18, choice.Foreground, "Microsoft YaHei UI", preview);
                if (active)
                    Caption("✓", 121, 0, 26, 44, 19, choice.Accent, "Segoe UI Symbol", preview);
                tile.MouseEnter += delegate { tile.BorderBrush = accent; };
                tile.MouseLeave += delegate { tile.BorderBrush = active ? accent : line; };
                tile.MouseLeftButtonDown += (sender, e) =>
                {
                    e.Handled = true;
                    page.Focus();
                    SetTheme(choice);
                };
            }
            settings.Visibility = Visibility.Collapsed;
            page.PreviewMouseLeftButtonDown += (o, e) =>
            {
                if (settings.IsVisible && !settings.IsMouseOver)
                {
                    var p = e.GetPosition(page);
                    if (p.Y > 39 || p.X < 1372 - MarginTrim || p.X > 1414 - MarginTrim)
                        settings.Visibility = Visibility.Collapsed;
                }
            };
        }

        internal MainWindow(uint initial)
        {
            value = initial;
            Title = "Hex Deck";
            WindowStyle = WindowStyle.None;
            AllowsTransparency = true;
            ResizeMode = ResizeMode.CanMinimize;
            Width = Math.Min(1014, SystemParameters.WorkArea.Width * 0.93);
            Height = Width * 471 / 1448;
            WindowStartupLocation = WindowStartupLocation.CenterScreen;
            timer.Tick += delegate
            {
                status.Text = "";
                timer.Stop();
            };
            PreviewKeyDown += (o, e) =>
            {
                if (e.Key == Key.Escape)
                {
                    Finish(true);
                    settings.Visibility = Visibility.Collapsed;
                }
            };
            try
            {
                if (File.Exists(pref))
                    theme = ThemePalette.Find(File.ReadAllText(pref).Trim());
            }
            catch (IOException)
            {
            }
            catch (UnauthorizedAccessException)
            {
            }
            Build();
        }
    }
}
