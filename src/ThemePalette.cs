using System;
using System.Windows.Media;

namespace HexDeck
{
    internal sealed class ThemePalette
    {
        public readonly string Id, Name;
        public readonly Brush Background, Panel, Line, Foreground, Muted, Accent, Off, Hover, OnAccent, Selection;

        public static readonly ThemePalette[] All = {
            new ThemePalette("dark", "深色", false, "0E1116", "181D25", "343D49", "F3F6FA", "AAB8CB", "86D5BE", "252C37", "28423F"),
            new ThemePalette("light", "浅色", true, "F2F5F8", "FFFFFF", "D2DBE4", "162533", "516478", "08745F", "EFF3F6", "D4EEE7"),
            new ThemePalette("ocean", "深海", false, "081523", "10263C", "294966", "EBF6FF", "A6C4DD", "62CEFF", "1D3953", "205274"),
            new ThemePalette("glacier", "冰川", true, "E6F0FA", "F8FCFF", "BFD5EC", "122C4B", "435E7E", "215BB1", "DFECFA", "CEDFF9"),
            new ThemePalette("violet", "暮紫", false, "161124", "241C36", "48395F", "F6F0FF", "C3B3D9", "C9A4FF", "36294D", "50386E"),
            new ThemePalette("sakura", "樱花", true, "FBEFF3", "FFFAFC", "E9C9D5", "432234", "795366", "AC325F", "F7E4EB", "F5D3E1"),
            new ThemePalette("amber", "琥珀", false, "19140F", "292119", "504130", "FFF4E2", "D6BFA4", "FFBF59", "3D3124", "574126"),
            new ThemePalette("matcha", "抹茶", true, "EFF2E4", "FCFDF6", "D0DABC", "24331D", "526644", "476828", "E7EED9", "D6E6BD")
        };

        ThemePalette(string id, string name, bool light, string background, string panel, string line,
                     string foreground, string muted, string accent, string off, string hover)
        {
            Id = id;
            Name = name;
            Background = Paint(background);
            Panel = Paint(panel);
            Line = Paint(line);
            Foreground = Paint(foreground);
            Muted = Paint(muted);
            Accent = Paint(accent);
            Off = Paint(off);
            Hover = Paint(hover);
            OnAccent = light ? Brushes.White : Background;
            Selection = Paint("22" + accent);
        }

        public static ThemePalette Find(string id)
        {
            return Array.Find(All, item => item.Id == id) ?? All[0];
        }

        static Brush Paint(string code)
        {
            var brush = (SolidColorBrush)new BrushConverter().ConvertFromString("#" + code);
            brush.Freeze();
            return brush;
        }
    }
}
