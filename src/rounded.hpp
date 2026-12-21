#pragma once
#include <algorithm>
#include <cmath>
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
        // Smooth coverage across the curve, keeping the straight one-pixel
        // border at full opacity. The inner arc shares the outer arc's center.
        constexpr int count = 255;
        auto coverage = [](double distance) {
            double t = std::clamp(0.5 + distance / 1.5, 0.0, 1.0);
            return int(255 * t * t * (3 - 2 * t) + 0.5);
        };
        for (int y = 0; y < r; ++y)
            for (int x = 0; x < r; ++x)
            {
                double distance = r - std::sqrt((x + 0.5) * (x + 0.5) + (y + 0.5) * (y + 0.5));
                int covered = coverage(distance);
                int inside = coverage(distance - 1);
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

    bool updateCorner(HWND corner, int index, COLORREF color)
    {
        if (!previous)
            return false;
        const int r = side / 2;
        prepare(r, color, color);
        POINT from{(index % 2) * r, (index / 2) * r};
        SIZE size{r, r};
        BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        return UpdateLayeredWindow(corner, nullptr, nullptr, &size, source, &from, 0, &blend, ULW_ALPHA);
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

// Keep the native edit controls and the main window opaque. Only the four
// tiny corner tiles require per-pixel alpha. Owned windows follow the owner
// in the Z order and are destroyed by Windows along with it.
class WindowCorners
{
    HWND tiles[4]{};
    int radius = 0;

  public:
    void position(HWND owner)
    {
        if (!radius)
            return;
        RECT rect;
        GetWindowRect(owner, &rect);
        bool show = IsWindowVisible(owner) && !IsIconic(owner);
        for (int i = 0; i < 4; ++i)
        {
            int x = (i & 1) ? rect.right - radius : rect.left;
            int y = (i & 2) ? rect.bottom - radius : rect.top;
            SetWindowPos(tiles[i], nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE |
                         (show ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
        }
    }

    void refresh(HWND owner, int r, COLORREF color)
    {
        RECT client;
        GetClientRect(owner, &client);
        const int w = client.right, h = client.bottom;
        if (r < 1 || w < 2*r || h < 2*r || IsIconic(owner))
            return;

        HDC dc = GetDC(owner);
        RoundedBoxes corners(dc, r);
        ReleaseDC(owner, dc);
        radius = 0;
        bool ready = true;
        for (int i = 0; i < 4; ++i)
        {
            if (!tiles[i])
                tiles[i] = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                                           L"STATIC", L"", WS_POPUP, 0, 0, r, r, owner, nullptr,
                                           GetModuleHandleW(nullptr), nullptr);
            if (!tiles[i] || !corners.updateCorner(tiles[i], i, color))
                ready = false;
        }
        if (!ready)
        {
            for (HWND tile : tiles)
                if (tile) ShowWindow(tile, SW_HIDE);
            SetWindowRgn(owner, CreateRoundRectRgn(0, 0, w+1, h+1, 2*r, 2*r), TRUE);
            return;
        }
        HRGN body = CreateRectRgn(r, 0, w-r, h);
        HRGN middle = CreateRectRgn(0, r, w, h-r);
        CombineRgn(body, body, middle, RGN_OR);
        DeleteObject(middle);
        if (!SetWindowRgn(owner, body, TRUE))
            DeleteObject(body);
        radius = r;
        position(owner);
    }
};
