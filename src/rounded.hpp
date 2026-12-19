#pragma once
#include <algorithm>
#include <windows.h>

// Four mirrored, premultiplied BGRA corners. Only the curved pixels need
// subpixel coverage; straight edges, text and the frame stay at native DPI.
class RoundedBoxes
{
    HDC target, source;
    HBITMAP bitmap = nullptr;
    HGDIOBJ previous = nullptr;
    DWORD *bits = nullptr;
    int side;
    int lastRadius = 0;
    COLORREF lastFill = 0, lastBorder = 0;

    void prepare(int r, COLORREF fill, COLORREF border)
    {
        if (r == lastRadius && fill == lastFill && border == lastBorder)
            return;
        if (lastRadius)
            GdiFlush(); // GDI must finish reading the DIB before CPU writes.
        lastRadius = r;
        lastFill = fill;
        lastBorder = border;
        constexpr int samples = 8;
        constexpr int count = samples * samples;
        const int outer = 2 * samples * r;
        const int inner = 2 * samples * (r - 1);
        for (int y = 0; y < r; ++y)
            for (int x = 0; x < r; ++x)
            {
                int covered = 0, inside = 0;
                for (int v = 0; v < samples; ++v)
                    for (int u = 0; u < samples; ++u)
                    {
                        int dx = 2 * (x * samples + u) + 1;
                        int dy = 2 * (y * samples + v) + 1;
                        int d = dx * dx + dy * dy;
                        covered += d <= outer * outer;
                        inside += d <= inner * inner;
                    }
                auto channel = [&](int f, int b) -> DWORD {
                    return (inside * f + (covered - inside) * b + count / 2) / count;
                };
                DWORD pixel = (channel(255, 255) << 24) |
                              (channel(GetRValue(fill), GetRValue(border)) << 16) |
                              (channel(GetGValue(fill), GetGValue(border)) << 8) |
                              channel(GetBValue(fill), GetBValue(border));
                for (int row : {r - 1 - y, r + y})
                    bits[row * side + r - 1 - x] = bits[row * side + r + x] = pixel;
            }
    }

  public:
    RoundedBoxes(HDC dc, int maxRadius) : target(dc), source(CreateCompatibleDC(dc)), side(2 * maxRadius)
    {
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = side;
        info.bmiHeader.biHeight = -side;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        void *data = nullptr;
        bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &data, nullptr, 0);
        bits = static_cast<DWORD *>(data);
        if (source && bitmap)
            previous = SelectObject(source, bitmap);
    }
    RoundedBoxes(const RoundedBoxes &) = delete;
    RoundedBoxes &operator=(const RoundedBoxes &) = delete;
    ~RoundedBoxes()
    {
        if (previous)
            SelectObject(source, previous);
        if (bitmap)
            DeleteObject(bitmap);
        if (source)
            DeleteDC(source);
    }

    void draw(RECT b, COLORREF fill, COLORREF edge, int radius)
    {
        int r = std::min({radius, side / 2, int(b.right - b.left) / 2, int(b.bottom - b.top) / 2});
        auto solid = [&](LONG x, LONG y, LONG right, LONG bottom, COLORREF color) {
            RECT rect{x, y, right, bottom};
            SetDCBrushColor(target, color);
            FillRect(target, &rect, (HBRUSH)GetStockObject(DC_BRUSH));
        };
        if (!previous || r <= 0)
        {
            solid(b.left, b.top, b.right, b.bottom, fill);
            return;
        }
        solid(b.left + r, b.top, b.right - r, b.bottom, fill);
        solid(b.left, b.top + r, b.right, b.bottom - r, fill);
        if (fill != edge)
        {
            solid(b.left + r, b.top, b.right - r, b.top + 1, edge);
            solid(b.left + r, b.bottom - 1, b.right - r, b.bottom, edge);
            solid(b.left, b.top + r, b.left + 1, b.bottom - r, edge);
            solid(b.right - 1, b.top + r, b.right, b.bottom - r, edge);
        }
        prepare(r, fill, edge);
        for (int j = 0; j < 2; ++j)
            for (int i = 0; i < 2; ++i)
                AlphaBlend(target, i ? b.right - r : b.left, j ? b.bottom - r : b.top, r, r, source, i * r,
                           j * r, r, r, {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA});
    }
};
