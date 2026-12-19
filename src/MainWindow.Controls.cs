using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;

namespace HexDeck
{
    internal sealed partial class MainWindow : Window
    {
        T Put<T>(T item, double x, double y, double w, double h, Canvas parent = null)
            where T : FrameworkElement
        {
            item.Width = w;
            item.Height = h;
            Canvas.SetLeft(item, parent == null ? x - MarginTrim : x);
            Canvas.SetTop(item, y);
            (parent ?? page).Children.Add(item);
            return item;
        }

        Border Box(double x, double y, double w, double h, Brush color, Brush edge, int r = 10,
                   Canvas parent = null)
        {
            return Put(new Border { Background = color, BorderBrush = edge,
                                    BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(r) },
                       x, y, w, h, parent);
        }

        TextBlock Text(string s, double size, Brush color, string font = "Microsoft YaHei UI")
        {
            return new TextBlock { Text = s,
                                   FontSize = size,
                                   Foreground = color,
                                   FontFamily = new FontFamily(font),
                                   FontWeight = FontWeights.SemiBold,
                                   VerticalAlignment = VerticalAlignment.Center,
                                   TextAlignment = TextAlignment.Center };
        }

        void Caption(string s, int x, int y, int w, int h, double size, Brush color,
                     string font = "Microsoft YaHei UI", Canvas parent = null)
        {
            Put(new Border { Child = Text(s, size, color, font) }, x, y, w, h, parent);
        }

        Border MakeButton(string s, int x, int y, int w, int h, Action action, bool flat = false,
                          string font = "Microsoft YaHei UI", Canvas parent = null, int iconSize = 23)
        {
            var b = Box(x, y, w, h, flat ? Brushes.Transparent : off, flat ? Brushes.Transparent : line, 6,
                        parent);
            b.Child = Text(s, flat ? iconSize : 19, fg, font);
            b.Cursor = Cursors.Hand;
            b.MouseEnter += delegate
            {
                if (b == modes[(int)mode])
                    return;
                b.Background = s == "\uE8BB" ? Brushes.IndianRed : hover;
            };
            b.MouseLeave += delegate
            {
                b.Background = flat ? Brushes.Transparent : off;
                StyleModes();
            };
            b.MouseLeftButtonDown += (o, e) =>
            {
                e.Handled = true;
                page.Focus();
                action();
            };
            return b;
        }

        void StyleModes()
        {
            track.Background = rotate ? accent : line;
            knob.Background = rotate ? theme.OnAccent : muted;
            Canvas.SetLeft(knob, rotate ? 79 : 58);
            for (int i = 0; i < modes.Length; i++)
            {
                var b = modes[i];
                b.Background = i == (int)mode ? accent : Brushes.Transparent;
                ((TextBlock)b.Child).Foreground = i == (int)mode ? theme.OnAccent : fg;
            }
        }

        Border Tool(string title, int x, int width, Action action)
        {
            var b = MakeButton(title, x, 251, width, 40, action, true);
            var t = (TextBlock)b.Child;
            t.FontSize = 18;
            t.FontWeight = FontWeights.Medium;
            return b;
        }

        void BuildToolbar()
        {
            Caption("刷子", 242, 250, 54, 42, 18, muted);
            Box(308, 247, 364, 48, bg, line, 9);
            string[] labels = { "复制", "置 0", "置 1", "置反" };
            string[] hints = { "松开左键复制选中的二进制位", "将框选位置为 0", "将框选位置为 1",
                               "翻转框选位" };
            for (int i = 0; i < 4; i++)
            {
                int k = i;
                modes[i] = Tool(labels[i], 312 + 89 * i, 88,
                                () =>
                                {
                                    mode = (BrushMode)k;
                                    StyleModes();
                                });
                modes[i].ToolTip = hints[i];
            }
            var rotation = Tool("", 788, 106,
                                () =>
                                {
                                    rotate = !rotate;
                                    StyleModes();
                                });
            rotation.ToolTip = "旋转开启时，移出的位从另一端补回。关闭时补 0。";
            var toggle = new Canvas();
            rotation.Child = toggle;
            Caption("旋转", 4, 0, 46, 38, 18, fg, "Microsoft YaHei UI", toggle);
            track = Box(54, 6, 47, 26, line, Brushes.Transparent, 13, toggle);
            knob = Box(58, 10, 18, 18, fg, Brushes.Transparent, 9, toggle);
            Box(906, 247, 208, 48, off, line, 9);
            Box(1010, 258, 1, 26, line, line, 0);
            for (int i = 0; i < 2; i++)
            {
                int k = i;
                Tool(i == 0 ? "← 左移" : "右移 →", 910 + 103 * i, 97,
                     () =>
                     {
                         value = BitOperations.Shift(value, k == 0, rotate);
                         Refresh();
                     });
            }
            Box(1228, 247, 208, 48, off, line, 9);
            Box(1332, 258, 1, 26, line, line, 0);
            Tool("清零", 1232, 97, ClearAll).ToolTip = "清零全部 32 位";
            Tool("取反", 1335, 97, InvertAll).ToolTip = "翻转全部 32 位";
            StyleModes();
        }

        void ClearAll()
        {
            value = 0;
            Refresh();
        }

        void InvertAll()
        {
            value = ~value;
            Refresh();
        }
    }
}
