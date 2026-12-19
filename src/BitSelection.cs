using System;
using System.Windows;

namespace HexDeck
{
    // All coordinates are in the unscaled canvas, shared by drawing and hit testing.
    internal static class BitLayout
    {
        public static readonly Rect Panel = new Rect(20, 232, 1408, 219);
        public static Rect Cell(int bit)
        {
            int index = 31 - bit;
            return new Rect(48 + index / 4 * 170 + index % 4 * 39, 345, 34, 42);
        }

        public static uint Hit(Point p)
        {
            for (int bit = 0; bit < 32; bit++)
                if (Cell(bit).Contains(p))
                    return 1u << bit;
            return 0;
        }
    }

    // One instance per mouse press. All previews use the original snapshot.
    internal sealed class BitSelection
    {
        const double DragThreshold = 5;
        readonly Point origin;
        readonly uint clicked;
        readonly BrushMode mode;
        bool leftCell;
        public uint Original { get; private set; }
        public uint Mask { get; private set; }
        public Rect Bounds { get; private set; }
        public bool Dragging { get; private set; }
        public uint Preview
        {
            get {
                return BitOperations.Apply(Original, Mask, mode);
            }
        }

        public uint Result
        {
            get {
                return Dragging ? Preview : Original ^ clicked;
            }
        }

        public string CopiedText
        {
            get {
                return Dragging && mode == BrushMode.Copy && Mask != 0
                           ? BitOperations.CopyBits(Original, Mask)
                           : null;
            }
        }

        public BitSelection(Point point, uint value, BrushMode brush)
        {
            origin = point;
            Original = value;
            mode = brush;
            clicked = BitLayout.Hit(point);
        }

        public void Move(Point point)
        {
            Rect panel = BitLayout.Panel;
            point.X = Math.Max(panel.Left, Math.Min(panel.Right, point.X));
            point.Y = Math.Max(panel.Top, Math.Min(panel.Bottom, point.Y));
            Bounds = new Rect(origin, point);
            bool nearOrigin = Bounds.Width < DragThreshold && Bounds.Height < DragThreshold;
            // Once a drag starts, returning to its origin must never toggle a bit.
            Dragging |= !nearOrigin;
            Mask = 0;
            if (nearOrigin)
                return;
            uint current = BitLayout.Hit(point);
            leftCell |= current != clicked;
            if (leftCell && clicked != 0 && current == clicked)
                return;
            for (int bit = 0; bit < 32; bit++)
            {
                // A horizontal stroke also counts even when its height is zero.
                if (BitLayout.Cell(bit).IntersectsWith(Bounds))
                    Mask |= 1u << bit;
            }
        }
    }
}
