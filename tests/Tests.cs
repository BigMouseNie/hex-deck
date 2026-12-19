using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.IO;

namespace HexDeck
{
    internal static class Tests
    {
        static int checks;
        static void Check(bool condition, string message)
        {
            checks++;
            if (!condition)
                throw new Exception(message);
        }

        static Point Center(int bit)
        {
            Rect r = BitLayout.Cell(bit);
            return new Point(r.X + r.Width / 2, r.Y + r.Height / 2);
        }

        const uint Sample = 0x3A6485D1;
        static void TestNumbers()
        {
            uint n;
            Check(BitOperations.TryParse("0x3a6485d1", true, out n) && n == Sample, "hex");
            Check(BitOperations.TryParse("4294967295", false, out n) && n == uint.MaxValue, "maximum");
            Check(!BitOperations.TryParse("4294967296", false, out n), "overflow");
            Check(!BitOperations.TryParse("000000000", true, out n), "hex width");
            Check(!BitOperations.TryParse("-1", false, out n), "negative input");
            Check(BitOperations.Shift(0x80000001, true, false) == 2, "left shift");
            Check(BitOperations.Shift(0x80000001, false, false) == 0x40000000, "right shift");
            Check(BitOperations.Shift(0x80000001, true, true) == 3, "rotate left");
            Check(BitOperations.Shift(1, false, true) == 0x80000000, "rotate right");
            Check(BitOperations.CopyBits(Sample, 0xF0000000) == "0011", "leading zeros");
        }

        static void TestGestures(BrushMode mode)
        {
            for (int from = 0; from < 32; from++)
            {
                var click = new BitSelection(Center(from), Sample, mode);
                click.Move(Center(from) + new Vector(1, 1));
                Check(click.Result == (Sample ^ (1u << from)) && click.CopiedText == null, "single click");
                for (int to = 0; to < 32; to++)
                {
                    var drag = new BitSelection(Center(from), Sample, mode);
                    drag.Move(Center(to) + new Vector(0, 8));
                    uint expected = Sample;
                    string bits = "";
                    for (int i = Math.Max(from, to); i >= Math.Min(from, to); i--)
                    {
                        uint bit = 1u << i;
                        bits += (Sample & bit) == 0 ? "0" : "1";
                        if (mode == BrushMode.Clear)
                            expected &= ~bit;
                        if (mode == BrushMode.Set)
                            expected |= bit;
                        if (mode == BrushMode.Invert)
                            expected ^= bit;
                    }
                    Check(drag.Preview == expected && drag.Result == expected &&
                              drag.CopiedText == (mode == BrushMode.Copy ? bits : null),
                          mode + " " + from + " to " + to);
                    drag.Move(Center(from));
                    Check(drag.Result == Sample && drag.CopiedText == null, "return to origin");
                }
            }
            var area = new BitSelection(new Point(26, 240), Sample, mode);
            area.Move(Center(5));
            Check(area.Mask == 0xFFFFFFE0, "panel selection");
            area.Move(new Point(Center(5).X, 330));
            Check(area.Mask == 0 && area.Result == Sample && area.CopiedText == null, "vertical cancel");
            area.Move(new Point(2000, 800));
            Check(area.Bounds.BottomRight == BitLayout.Panel.BottomRight && area.Mask == uint.MaxValue,
                  "clamp");
            var reverse = new BitSelection(new Point(1410, 430), Sample, mode);
            reverse.Move(Center(5));
            Check(reverse.Mask == 63, "reverse selection");
            reverse.Move(new Point(24, 400));
            Check(reverse.Mask == 0, "below row");
        }
        [STAThread]
        static int Main()
        {
            try
            {
                TestNumbers();
                foreach (BrushMode mode in Enum.GetValues(typeof(BrushMode)))
                    TestGestures(mode);
                MainWindow.TestWindow();
                Console.WriteLine("Passed {0} checks and WPF smoke tests.", checks);
                return 0;
            }
            catch (Exception e)
            {
                Console.Error.WriteLine(e);
                return 1;
            }
        }
    }

    // Compiled only by build.ps1 -Test. Never reads or writes the clipboard.
    internal sealed partial class MainWindow
    {
        internal static void TestWindow()
        {
            var window = new MainWindow(0);
            window.hex.Text = "0x3A6485D1";
            if (window.dec.Text != "979666385")
                throw new Exception("input sync");
            window.mode = BrushMode.Set;
            window.selection =
                new BitSelection(new Point(BitLayout.Cell(20).X + 17, 366), window.value, window.mode);
            window.Track(new Point(BitLayout.Cell(15).X + 17, 366));
            if (window.hex.Text != "3A7F85D1")
                throw new Exception("live preview");
            window.Track(new Point(BitLayout.Cell(19).X + 17, 366));
            if (window.hex.Text != "3A7C85D1")
                throw new Exception("reverse preview");
            window.Finish(true);
            if (window.hex.Text != "3A6485D1")
                throw new Exception("cancel");
            window.ClearAll();
            if (window.dec.Text != "0")
                throw new Exception("clear");
            window.InvertAll();
            if (window.hex.Text != "FFFFFFFF" || window.dec.Text != "4294967295")
                throw new Exception("invert");
            window.value = 0x3A6485D1;
            foreach (var palette in ThemePalette.All)
            {
                window.theme = ThemePalette.Find(palette.Id);
                if (window.theme != palette)
                    throw new Exception("theme restore");
                window.Build();
                if (window.value != 0x3A6485D1 || window.mode != BrushMode.Set ||
                    window.cells[0].Background != palette.Accent || window.cells[1].Background != palette.Off)
                    throw new Exception("theme switch");
                var page = window.page;
                var size = new Size(page.Width, page.Height);
                page.Measure(size);
                page.Arrange(new Rect(size));
                page.UpdateLayout();
                for (int i = 0; i < 32; i++)
                {
                    var cell = window.cells[i];
                    var position = cell.TranslatePoint(new Point(), page);
                    if (new Rect(position, cell.RenderSize) != BitLayout.Cell(i))
                        throw new Exception("hit test alignment");
                }
                var bmp =
                    new RenderTargetBitmap((int)size.Width, (int)size.Height, 96, 96, PixelFormats.Pbgra32);
                bmp.Render(page);
                var png = new PngBitmapEncoder();
                png.Frames.Add(BitmapFrame.Create(bmp));
                using (var file = File.Create("bin/" + palette.Id + ".png")) png.Save(file);
            }
            window.settings.Visibility = Visibility.Visible;
            window.page.Measure(new Size(1448, 471));
            window.page.Arrange(new Rect(0, 0, 1448, 471));
            window.page.UpdateLayout();
            if (window.settings.ActualHeight < 290)
                throw new Exception("theme menu layout");
            var preview = new RenderTargetBitmap(1448, 471, 96, 96, PixelFormats.Pbgra32);
            preview.Render(window.page);
            var menu = new PngBitmapEncoder();
            menu.Frames.Add(BitmapFrame.Create(preview));
            using (var file = File.Create("bin/themes.png")) menu.Save(file);
            window.Close();
        }
    }
}
