#pragma once
#include <algorithm>
#include <cstdint>
#include <cwchar>
#include <cwctype>

using Word = std::uint32_t;
enum class Mode
{
    Copy,
    Clear,
    Set,
    Invert
};
struct Point
{
    int x, y;
};
struct Rect
{
    int x, y, w, h;
    bool has(Point p) const
    {
        return p.x >= x && p.x < x + w && p.y >= y && p.y < y + h;
    }
    bool overlaps(Rect b) const
    {
        return x <= b.x + b.w && x + w >= b.x && y <= b.y + b.h && y + h >= b.y;
    }
};
constexpr Rect panel{20, 232, 1408, 219};
inline Rect cell(int i)
{
    int j = 31 - i;
    return {48 + j / 4 * 170 + j % 4 * 39, 345, 34, 42};
}
inline Word hit(Point p)
{
    for (int i = 0; i < 32; ++i)
        if (cell(i).has(p))
            return 1u << i;
    return 0;
}
inline bool parse(const wchar_t *s, bool hex, Word &out)
{
    while (iswspace(*s))
        ++s;
    if (hex && *s == L'0' && (s[1] == L'x' || s[1] == L'X'))
        s += 2;
    int digits = 0;
    Word n = 0, base = hex ? 16 : 10;
    for (; *s && !iswspace(*s); ++s)
    {
        int c = towupper(*s);
        Word d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 16;
        if (d >= base || n > (UINT32_MAX - d) / base)
            return false;
        n = n * base + d;
        ++digits;
    }
    while (iswspace(*s))
        ++s;
    if (*s || !digits || (hex && digits > 8))
        return false;
    out = n;
    return true;
}
inline Word shift(Word n, bool left, bool rotate)
{
    return left ? (n << 1) | (rotate ? n >> 31 : 0) : (n >> 1) | (rotate ? n << 31 : 0);
}
// The snapshot is immutable for the lifetime of a gesture.
struct Gesture
{
    Point origin{};
    Word original = 0, clicked = 0, mask = 0;
    Mode mode = Mode::Copy;
    bool active = false, dragged = false, leftCell = false;
    Rect bounds{};
    void begin(Point p, Word n, Mode m)
    {
        *this = Gesture{};
        active = true;
        origin = p;
        clicked = hit(p);
        original = n;
        mode = m;
    }
    void move(Point p)
    {
        p.x = std::clamp(p.x, panel.x, panel.x + panel.w);
        p.y = std::clamp(p.y, panel.y, panel.y + panel.h);
        bounds = {std::min(p.x, origin.x), std::min(p.y, origin.y), std::abs(p.x - origin.x),
                  std::abs(p.y - origin.y)};
        mask = 0;
        if (bounds.w < 5 && bounds.h < 5)
            return;
        dragged = true;
        Word now = hit(p);
        leftCell |= now != clicked;
        if (leftCell && clicked && now == clicked)
            return;
        for (int i = 0; i < 32; i++)
            if (bounds.overlaps(cell(i)))
                mask |= 1u << i;
    }
    Word preview() const
    {
        switch (mode)
        {
        case Mode::Clear:
            return original & ~mask;
        case Mode::Set:
            return original | mask;
        case Mode::Invert:
            return original ^ mask;
        default:
            return original;
        }
    }
    Word result() const
    {
        return dragged ? preview() : original ^ clicked;
    }
    bool copy(wchar_t (&s)[33]) const
    {
        if (!dragged || mode != Mode::Copy || !mask)
            return false;
        int k = 0;
        for (int i = 31; i >= 0; i--)
            if (mask & (1u << i))
                s[k++] = original & (1u << i) ? L'1' : L'0';
        s[k] = 0;
        return true;
    }
};
