using System;
using System.Globalization;

namespace HexDeck
{
    internal enum BrushMode
    {
        Copy,
        Clear,
        Set,
        Invert
    }

    internal static class BitOperations
    {
        public static bool TryParse(string text, bool hex, out uint value)
        {
            value = 0;
            string s = text.Trim();
            if (hex && s.StartsWith("0x", StringComparison.OrdinalIgnoreCase))
                s = s.Substring(2);
            if (hex && s.Length > 8)
                return false;
            return uint.TryParse(s, hex ? NumberStyles.HexNumber : NumberStyles.None,
                                 CultureInfo.InvariantCulture, out value);
        }

        public static uint Shift(uint value, bool left, bool rotate)
        {
            if (left)
                return (value << 1) | (rotate ? value >> 31 : 0u);
            return (value >> 1) | (rotate ? value << 31 : 0u);
        }

        public static uint Apply(uint original, uint mask, BrushMode mode)
        {
            switch (mode)
            {
            case BrushMode.Copy:
                return original;
            case BrushMode.Clear:
                return original & ~mask;
            case BrushMode.Set:
                return original | mask;
            case BrushMode.Invert:
                return original ^ mask;
            default:
                throw new ArgumentOutOfRangeException("mode");
            }
        }

        public static string CopyBits(uint value, uint mask)
        {
            var bits = new System.Text.StringBuilder(32);
            for (int i = 31; i >= 0; i--)
            {
                uint bit = 1u << i;
                if ((mask & bit) != 0)
                    bits.Append((value & bit) == 0 ? '0' : '1');
            }
            return bits.ToString();
        }
    }
}
