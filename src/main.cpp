#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include "editor.hpp"
#include <cstdio>
#include <cstring>
#include <windows.h>
#include <windowsx.h>
#include "rounded.hpp"

namespace
{
using Color = COLORREF;
constexpr Color color(unsigned n)
{
    return RGB(n >> 16, (n >> 8) & 255, n & 255);
}
struct Palette
{
    const char *id;
    const wchar_t *name;
    bool light;
    Color bg, panel, line, fg, muted, accent, off, hover;
    Color ink() const
    {
        return light ? RGB(255, 255, 255) : bg;
    }
};
constexpr Palette palettes[] = {
    {"dark", L"Dark", false, color(0x0E1116), color(0x181D25), color(0x343D49), color(0xF3F6FA),
     color(0xAAB8CB), color(0x86D5BE), color(0x252C37), color(0x28423F)},
    {"light", L"Light", true, color(0xF2F5F8), color(0xFFFFFF), color(0xD2DBE4), color(0x162533),
     color(0x516478), color(0x08745F), color(0xEFF3F6), color(0xD4EEE7)},
    {"ocean", L"Ocean", false, color(0x081523), color(0x10263C), color(0x294966), color(0xEBF6FF),
     color(0xA6C4DD), color(0x62CEFF), color(0x1D3953), color(0x205274)},
    {"glacier", L"Ice", true, color(0xE6F0FA), color(0xF8FCFF), color(0xBFD5EC), color(0x122C4B),
     color(0x435E7E), color(0x215BB1), color(0xDFECFA), color(0xCEDFF9)},
    {"violet", L"Violet", false, color(0x161124), color(0x241C36), color(0x48395F), color(0xF6F0FF),
     color(0xC3B3D9), color(0xC9A4FF), color(0x36294D), color(0x50386E)},
    {"sakura", L"Rose", true, color(0xFBEFF3), color(0xFFFAFC), color(0xE9C9D5), color(0x432234),
     color(0x795366), color(0xAC325F), color(0xF7E4EB), color(0xF5D3E1)},
    {"amber", L"Amber", false, color(0x19140F), color(0x292119), color(0x504130), color(0xFFF4E2),
     color(0xD6BFA4), color(0xFFBF59), color(0x3D3124), color(0x574126)},
    {"matcha", L"Matcha", true, color(0xEFF2E4), color(0xFCFDF6), color(0xD0DABC), color(0x24331D),
     color(0x526644), color(0x476828), color(0xE7EED9), color(0xD6E6BD)}};
constexpr Rect buttons[] = {{1236, 1, 42, 38}, {1286, 1, 42, 38}, {1336, 1, 42, 38}, {1386, 1, 42, 38},
                            {618, 125, 50, 50}, {1334, 125, 50, 50},
                            {162, 251, 120, 40}, {282, 251, 120, 40}, {402, 251, 120, 40}, {522, 251, 120, 40},
                            {725, 251, 133, 40}, {874, 251, 97, 40}, {977, 251, 97, 40}, {1196, 251, 97, 40},
                            {1299, 251, 97, 40}};
enum Action
{
    Pin,
    Settings,
    Minimize,
    Close,
    CopyHex,
    CopyDec,
    CopyBits,
    ClearBits,
    SetBits,
    InvertBits,
    Rotate,
    Left,
    Right,
    Clear,
    Invert
};
constexpr Rect menuBox{1068, 42, 360, 294};
Rect tile(int i)
{
    return {1084 + i % 2 * 168, 88 + i / 2 * 58, 158, 48};
}
Rect input(int i)
{
    return i ? Rect{782, 119, 535, 65} : Rect{131, 119, 470, 65};
}

struct App
{
    HWND window{}, edit[2]{};
    Word value = 0;
    Gesture gesture;
    WindowCorners corners;
    Mode mode = Mode::Copy;
    bool rotate = false, menu = false, syncing = false;
    int hot = -1, theme = 0, invalid = -1;
    double scale = 1;
    HFONT fonts[9]{};
    HBRUSH background{};
    wchar_t message[100]{}, path[MAX_PATH]{};
    const Palette &colors() const
    {
        return palettes[theme];
    }
    int px(int x) const
    {
        return int(x * scale + 0.5);
    }
    RECT pixels(Rect r) const
    {
        return {px(r.x), px(r.y), px(r.x + r.w), px(r.y + r.h)};
    }
    void redraw()
    {
        InvalidateRect(window, nullptr, FALSE);
    }
    void tell(const wchar_t *s)
    {
        lstrcpynW(message, s, 100);
        SetTimer(window, 1, 2000, nullptr);
        redraw();
    }
    void preference(bool save)
    {
        wchar_t dir[MAX_PATH];
        DWORD len = GetEnvironmentVariableW(L"LOCALAPPDATA", dir, MAX_PATH);
        if (!len || len > MAX_PATH - 22)
            return;
        wcscat(dir, L"\\HexDeck");
        if (save)
            CreateDirectoryW(dir, nullptr);
        swprintf(path, MAX_PATH, L"%ls\\theme.txt", dir);
        FILE *f = _wfopen(path, save ? L"wb" : L"rb");
        if (!f)
        {
            if (save)
                tell(L"Cannot save theme");
            return;
        }
        if (save)
            fputs(colors().id, f);
        else
        {
            char id[32]{};
            if (fgets(id, sizeof id, f))
            {
                id[strcspn(id, "\r\n")] = 0;
                for (int i = 0; i < 8; i++)
                    if (strcmp(id, palettes[i].id) == 0)
                        theme = i;
            }
        }
        fclose(f);
    }
    void applyTheme()
    {
        if (background)
            DeleteObject(background);
        background = CreateSolidBrush(colors().bg);
        corners.refresh(window, px(19), colors().bg);
        for (HWND h : edit)
            InvalidateRect(h, nullptr, TRUE);
        redraw();
    }
    void layout(UINT dpi)
    {
        RECT work{};
        MONITORINFO mi{};
        mi.cbSize = sizeof mi;
        GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &mi);
        work = mi.rcWork;
        constexpr double defaultWidth = 1014.0 * 0.75;
        scale = std::min(defaultWidth * dpi / 96, (work.right - work.left) * .93) / 1448;
        int w = px(1448), h = px(471);
        SetWindowPos(window, nullptr, 0, 0, w, h, SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE);
        corners.refresh(window, px(19), colors().bg);
        const int sizes[] = {23, 25, 22, 25, 28, 53, 20, 25, 22};
        for (int i = 0; i < 9; i++)
        {
            HFONT old = fonts[i];
            fonts[i] = CreateFontW(-px(sizes[i]), 0, 0, 0, i >= 6 ? FW_NORMAL : i == 0 ? FW_SEMIBOLD : FW_BOLD, FALSE,
                                   FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                                   i == 8   ? L"Microsoft YaHei UI"
                                   : i >= 6 ? L"Segoe MDL2 Assets"
                                   : i >= 2 ? L"Consolas"
                                            : L"Segoe UI");
            if (i == 5)
                for (auto e : edit)
                    SendMessageW(e, WM_SETFONT, (WPARAM)fonts[5], FALSE);
            if (old)
                DeleteObject(old);
        }
        for (int i = 0; i < 2; i++)
        {
            RECT r = pixels(input(i));
            MoveWindow(edit[i], r.left, r.top, r.right - r.left, r.bottom - r.top, TRUE);
        }
        redraw();
    }
    void format(int i, wchar_t *out) const
    {
        swprintf(out, 32, i ? L"%u" : L"%08X", value);
    }
    void sync(int except = -1)
    {
        syncing = true;
        for (int i = 0; i < 2; i++)
            if (i != except)
            {
                wchar_t s[32];
                format(i, s);
                SetWindowTextW(edit[i], s);
            }
        syncing = false;
        redraw();
    }
    void changed(int i)
    {
        if (syncing)
            return;
        wchar_t s[40];
        GetWindowTextW(edit[i], s, 40);
        if (parse(s, i == 0, value))
        {
            invalid = -1;
            message[0] = 0;
            sync(i);
        }
        else
        {
            invalid = i;
            tell(i ? L"Enter 0 to 4294967295" : L"Enter 1 to 8 hex digits");
        }
    }
    void clipboard(const wchar_t *s)
    {
        SIZE_T bytes = (wcslen(s) + 1) * sizeof(wchar_t);
        HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, bytes);
        void *p = data ? GlobalLock(data) : nullptr;
        if (p)
        {
            memcpy(p, s, bytes);
            GlobalUnlock(data);
            if (OpenClipboard(window))
            {
                bool ok = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, data);
                CloseClipboard();
                if (ok)
                {
                    wchar_t info[80];
                    swprintf(info, 80, L"Copied  %ls", s);
                    tell(info);
                    return;
                }
            }
        }
        if (data)
            GlobalFree(data);
        tell(L"Copy failed. Try again.");
    }
    void showMenu(bool open)
    {
        menu = open;
        ShowWindow(edit[1], open ? SW_HIDE : SW_SHOWNA);
        redraw();
    }
    bool pinned() const
    {
        return (GetWindowLongPtrW(window, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
    }
    int button(Point p) const
    {
        for (int i = 0; i <= Invert; i++)
            if (buttons[i].has(p))
                return i;
        return -1;
    }
    void press(Point p)
    {
        SetFocus(window);
        int id = button(p);
        if (menu)
        {
            showMenu(false);
            if (menuBox.has(p))
            {
                for (int i = 0; i < 8; i++)
                    if (tile(i).has(p))
                    {
                        theme = i;
                        applyTheme();
                        preference(true);
                    }
                return;
            }
            if (id == Settings)
                return;
        }
        switch (id)
        {
        case Pin:
            if (SetWindowPos(window, pinned() ? HWND_NOTOPMOST : HWND_TOPMOST, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE))
                tell(pinned() ? L"Always on top" : L"Unpinned");
            else
                tell(L"Cannot change window order");
            return;
        case Settings:
            showMenu(true);
            return;
        case Minimize:
            ShowWindow(window, SW_MINIMIZE);
            return;
        case Close:
            DestroyWindow(window);
            return;
        case CopyHex:
        case CopyDec: {
            wchar_t s[32];
            format(id == CopyDec, s);
            clipboard(s);
            return;
        }
        case Rotate:
            rotate = !rotate;
            break;
        case Left:
        case Right:
            value = shift(value, id == Left, rotate);
            break;
        case Clear:
            value = 0;
            break;
        case Invert:
            value = ~value;
            break;
        case -1:
            if (p.y < 42)
            {
                ReleaseCapture();
                SendMessageW(window, WM_NCLBUTTONDOWN, HTCAPTION, 0);
                return;
            }
            if (panel.has(p))
            {
                gesture.begin(p, value, mode);
                SetCapture(window);
            }
            return;
        default:
            mode = Mode(id - CopyBits);
            break;
        }
        sync();
    }
    void move(Point p)
    {
        if (gesture.active)
        {
            gesture.move(p);
            if (value != gesture.preview())
            {
                value = gesture.preview();
                sync();
            }
            else
                redraw();
        }
        else
        {
            int id = button(p);
            if (menu && menuBox.has(p))
            {
                id = -1;
                for (int i = 0; i < 8; i++)
                    if (tile(i).has(p))
                        id = 20 + i;
            }
            if (id != hot)
            {
                hot = id;
                redraw();
            }
            SetCursor(LoadCursorW(nullptr, id >= 0 || hit(p) ? IDC_HAND : IDC_ARROW));
        }
    }
    void finish(bool cancel)
    {
        if (!gesture.active)
            return;
        gesture.active = false;
        value = cancel ? gesture.original : gesture.result();
        ReleaseCapture();
        wchar_t s[33];
        if (!cancel && gesture.copy(s))
            clipboard(s);
        sync();
    }
    void draw(HDC dc);
};
App app;

void App::draw(HDC dc)
{
    const Palette &c = colors();
    SetBkMode(dc, TRANSPARENT);
    RoundedBoxes boxes(dc, px(13));
    auto box = [&](Rect r, Color fill, Color edge, int radius = 8) {
        boxes.draw(pixels(r), fill, edge, px(radius));
    };
    auto text = [&](Rect r, const wchar_t *s, int font, Color ink, int align = DT_CENTER) {
        RECT b = pixels(r);
        SelectObject(dc, fonts[font]);
        SetTextColor(dc, ink);
        DrawTextW(dc, s, -1, &b, align | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    };
    auto line = [&](int x, int y, int w, int h = 1) { box({x, y, w, h}, c.line, c.line, 0); };
    auto action = [&](int id, const wchar_t *s, int font = 0, bool active = false) {
        if (active || hot == id)
        {
            Color fill = active ? c.accent : id == Close ? RGB(200, 55, 60) : c.hover;
            box(buttons[id], fill, fill, 8);
        }
        text(buttons[id], s, font,
             active                        ? c.ink()
             : hot == Close && id == Close ? RGB(255, 255, 255)
                                           : c.fg);
    };
    box({0, 0, 1448, 471}, c.bg, c.bg, 0);
    text({20, 0, 130, 41}, L"Hex Deck", 1, c.fg, DT_LEFT);
    text({210, 0, 1000, 41}, message, 0, c.accent);
    action(Pin, pinned() ? L"\uE77A" : L"\uE718", 6, pinned());
    action(Settings, L"\uE713", 6);
    action(Minimize, L"\uE921", 6);
    action(Close, L"\uE8BB", 6);
    line(20, 41, 1408);
    wchar_t s[32];
    for (int i = 0; i < 2; i++)
    {
        int x = 20 + i * 716;
        box({x, 55, 692, 159}, c.panel, c.line, 11);
        text({x + 28, 58, 110, 48}, i ? L"DEC" : L"HEX", 1, c.fg, DT_LEFT);
        box({x + 28, 108, 636, 85}, c.bg,
            invalid == i            ? RGB(230, 90, 90)
            : GetFocus() == edit[i] ? c.accent
                                    : c.line,
            10);
        if (!i)
            text({x + 42, 108, 70, 85}, L"0x", 5, c.accent);
        if (menu && i)
        {
            format(1, s);
            text({782, 108, 535, 85}, s, 5, c.fg, DT_LEFT);
        }
        action(CopyHex + i, L"\uE8C8", 7);
    }
    box(panel, c.panel, c.line, 10);
    text({48, 250, 80, 42}, L"BIN", 1, c.fg, DT_LEFT);
    box({158, 247, 488, 48}, c.bg, c.line, 11);
    const wchar_t *labels[] = {L"Copy", L"Set 0", L"Set 1", L"Flip"};
    for (int i = 0; i < 4; i++)
        action(CopyBits + i, labels[i], 0, int(mode) == i);
    action(Rotate, L"");
    text({731, 250, 65, 42}, L"旋转", 8, c.fg);
    Color track = rotate ? c.accent : c.line, knob = rotate ? c.ink() : c.muted;
    box({806, 258, 47, 26}, track, track, 13);
    const int radius = px(9);
    const int cx = px(rotate ? 840 : 819), cy = px(271);
    boxes.draw({cx - radius, cy - radius, cx + radius, cy + radius}, knob, knob, radius);
    for (int x : {870, 1192})
    {
        box({x, 247, 208, 48}, c.off, c.line, 11);
        line(x + 104, 258, 1, 26);
    }
    action(Left, L"<<", 4);
    action(Right, L">>", 4);
    action(Clear, L"Clear");
    action(Invert, L"NOT");
    wchar_t hex[32];
    format(0, hex);
    for (int i = 0; i < 32; i++)
    {
        Rect r = cell(i);
        swprintf(s, 32, L"%d", i);
        text({r.x, 306, 34, 32}, s, 2, c.muted);
        bool on = value & (1u << i);
        bool marked = gesture.active && (gesture.mask & (1u << i));
        if (marked)
            box({r.x - 2, r.y - 2, 38, 46}, c.fg, c.fg, 10);
        box(r, on ? c.accent : c.off, on ? c.accent : c.line, 8);
        text(r, on ? L"1" : L"0", 4, on ? c.ink() : c.fg);
        if (i % 4 == 3)
        {
            line(r.x, 401, 151);
            s[0] = hex[(31 - i) / 4];
            s[1] = 0;
            text({r.x, 406, 151, 33}, s, 3, c.fg);
        }
    }
    if (gesture.active && gesture.dragged)
    {
        RECT b = pixels(gesture.bounds);
        b.right = std::max(b.left + 1, b.right);
        b.bottom = std::max(b.top + 1, b.bottom);
        HDC tint = CreateCompatibleDC(dc);
        HBITMAP pixel = CreateCompatibleBitmap(dc, 1, 1);
        auto original = SelectObject(tint, pixel);
        SetPixelV(tint, 0, 0, c.accent);
        AlphaBlend(dc, b.left, b.top, b.right - b.left, b.bottom - b.top, tint, 0, 0, 1, 1,
                   {AC_SRC_OVER, 0, 34, 0});
        SelectObject(tint, original);
        DeleteObject(pixel);
        DeleteDC(tint);
        SetDCBrushColor(dc, c.accent);
        FrameRect(dc, &b, (HBRUSH)GetStockObject(DC_BRUSH));
    }
    if (menu)
    {
        box(menuBox, c.panel, c.line, 10);
        text({1086, 48, 140, 36}, L"Theme", 0, c.fg, DT_LEFT);
        for (int i = 0; i < 8; i++)
        {
            Rect r = tile(i);
            auto &a = palettes[i];
            box(r, a.bg, i == theme || hot == 20 + i ? c.accent : c.line);
            box({r.x + 11, r.y + 13, 22, 22}, a.accent, a.accent, 5);
            text({r.x + 44, r.y, 89, 48}, a.name, 0, a.fg);
            if (i == theme)
                text({r.x + 121, r.y, 28, 48}, L"\uE73E", 6, a.accent);
        }
    }
}
void paint(HDC target)
{
    RECT r;
    GetClientRect(app.window, &r);
    HDC dc = CreateCompatibleDC(target);
    HBITMAP bitmap = CreateCompatibleBitmap(target, r.right, r.bottom);
    auto old = SelectObject(dc, bitmap);
    app.draw(dc);
    BitBlt(target, 0, 0, r.right, r.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
}
LRESULT CALLBACK procedure(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    Point p{int(GET_X_LPARAM(l) / app.scale), int(GET_Y_LPARAM(l) / app.scale)};
    switch (msg)
    {
    case WM_CREATE:
        app.window = h;
        app.preference(false);
        for (int i = 0; i < 2; i++)
        {
            app.edit[i] = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 1, 1,
                                          h, (HMENU)(INT_PTR)(101 + i), GetModuleHandleW(nullptr), nullptr);
            SendMessageW(app.edit[i], EM_SETLIMITTEXT, 32, 0);
        }
        app.applyTheme();
        app.layout(GetDpiForWindow(h));
        app.sync();
        return 0;
    case WM_WINDOWPOSCHANGED: {
        LRESULT result = DefWindowProcW(h, msg, w, l);
        app.corners.position(h);
        return result;
    }
    case WM_DPICHANGED: {
        auto r = (RECT *)l;
        SetWindowPos(h, nullptr, r->left, r->top, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
        app.layout(HIWORD(w));
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(w) == 101 || LOWORD(w) == 102)
        {
            if (HIWORD(w) == EN_CHANGE)
                app.changed(LOWORD(w) - 101);
            if (HIWORD(w) == EN_KILLFOCUS)
            {
                app.invalid = -1;
                app.sync();
            }
            if (HIWORD(w) == EN_SETFOCUS)
            {
                if (app.menu)
                    app.showMenu(false);
                app.redraw();
            }
        }
        return 0;
    case WM_CTLCOLOREDIT: {
        auto dc = (HDC)w;
        SetTextColor(dc, app.colors().fg);
        SetBkColor(dc, app.colors().bg);
        return (LRESULT)app.background;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        paint(dc);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        app.press(p);
        return 0;
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT track{sizeof track, TME_LEAVE, h, 0};
        TrackMouseEvent(&track);
        app.move(p);
        return 0;
    }
    case WM_MOUSELEAVE:
        app.hot = -1;
        app.redraw();
        return 0;
    case WM_LBUTTONUP:
        if (app.gesture.active)
        {
            app.move(p);
            app.finish(false);
        }
        return 0;
    case WM_CAPTURECHANGED:
    case WM_CANCELMODE:
        app.finish(true);
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE)
        {
            app.finish(true);
            if (app.menu)
                app.showMenu(false);
        }
        break;
    case WM_TIMER:
        KillTimer(h, 1);
        app.message[0] = 0;
        app.redraw();
        return 0;
    case WM_DESTROY:
        for (auto font : app.fonts)
            DeleteObject(font);
        DeleteObject(app.background);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}
HWND createWindow(HINSTANCE instance)
{
    WNDCLASSW wc{};
    wc.hInstance = instance;
    wc.lpfnWndProc = procedure;
    wc.lpszClassName = L"HexDeckNative";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    if (!RegisterClassW(&wc))
        return nullptr;
    return CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName, L"Hex Deck",
                           WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU | WS_CLIPCHILDREN, 0, 0, 1, 1, nullptr,
                           nullptr, instance, nullptr);
}
} // namespace
#ifndef NATIVE_TEST
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int show)
{
    parse(args, false, app.value);
    HWND h = createWindow(instance);
    if (!h)
        return 1;
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    SetWindowPos(h, nullptr, (work.left + work.right - app.px(1448)) / 2,
                 (work.top + work.bottom - app.px(471)) / 2, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    ShowWindow(h, show);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0)
    {
        if (m.message == WM_KEYDOWN)
        {
            if (m.wParam == VK_ESCAPE || m.wParam == VK_RETURN)
            {
                app.finish(true);
                if (app.menu)
                    app.showMenu(false);
                SetFocus(h);
                continue;
            }
            if (m.wParam == VK_TAB)
            {
                if (app.menu)
                    app.showMenu(false);
                SetFocus(app.edit[GetFocus() == app.edit[0]]);
                continue;
            }
            if (m.wParam == 'A' && GetKeyState(VK_CONTROL) < 0 && m.hwnd != h)
            {
                SendMessageW(m.hwnd, EM_SETSEL, 0, -1);
                continue;
            }
        }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}
#endif
