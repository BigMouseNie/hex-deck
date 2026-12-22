#define NATIVE_TEST
#include "../src/main.cpp"
#include <cassert>

static Point center(Rect r)
{
    return {r.x + r.w / 2, r.y + r.h / 2};
}
int wmain()
{
    Word n = 0;
    assert(parse(L"0x3a6485d1", true, n) && n == 979666385);
    assert(parse(L"4294967295", false, n) && n == UINT32_MAX);
    for (auto s : {L"", L"4294967296", L"12a", L"-1", L"  1 2"})
        assert(!parse(s, false, n));
    assert(!parse(L"0x000000000", true, n));
    assert(shift(0x80000001, true, false) == 2 && shift(0x80000001, false, false) == 0x40000000);
    assert(shift(0x80000001, true, true) == 3 && shift(1, false, true) == 0x80000000);
    constexpr Word sample = 0x3A6485D1;
    for (auto brush : {Mode::Copy, Mode::Clear, Mode::Set, Mode::Invert})
    {
        Gesture g;
        wchar_t text[33]{};
        for (int i = 0; i < 32; i++)
        {
            Point a = center(cell(i));
            g.begin(a, sample, brush);
            g.move({a.x + 1, a.y + 1});
            assert(g.result() == (sample ^ (1u << i)) && !g.copy(text));
            for (int j = 0; j < 32; j++)
            {
                Point b = center(cell(j));
                b.y += 8;
                g.begin(a, sample, brush);
                g.move(b);
                Word expected = sample;
                wchar_t bits[33]{};
                int k = 0;
                for (int bit = std::max(i, j); bit >= std::min(i, j); --bit)
                {
                    Word flag = 1u << bit;
                    bits[k++] = (sample & flag) ? L'1' : L'0';
                    if (brush == Mode::Set)
                        expected |= flag;
                    if (brush == Mode::Clear)
                        expected &= ~flag;
                    if (brush == Mode::Invert)
                        expected ^= flag;
                }
                assert(g.result() == expected && g.preview() == expected);
                assert(g.copy(text) == (brush == Mode::Copy));
                if (brush == Mode::Copy)
                    assert(wcscmp(text, bits) == 0);
                g.move(a);
                assert(g.result() == sample && !g.copy(text));
            }
        }
        g.begin({26, 240}, sample, brush);
        g.move(center(cell(5)));
        assert(g.mask == 0xffffffe0);
        g.move({1200, 330});
        assert(!g.mask && g.result() == sample && !g.copy(text));
        g.move({2000, 800});
        assert(g.mask == UINT32_MAX && g.bounds.w == 1402 && g.bounds.h == 211);
    }
    HWND h = createWindow(GetModuleHandleW(nullptr));
    assert(h);
    SetWindowTextW(app.edit[0], L"0x3A6485D1");
    assert(app.value == sample);
    app.press(center(buttons[SetBits]));
    app.press(center(cell(20)));
    app.move(center(cell(15)));
    assert(app.value == 0x3A7F85D1);
    app.move(center(cell(19)));
    assert(app.value == 0x3A7C85D1);
    app.finish(true);
    assert(app.value == sample);
    app.press(center(buttons[Clear]));
    app.press(center(buttons[Invert]));
    assert(app.value == UINT32_MAX);
    wchar_t decimal[32];
    GetWindowTextW(app.edit[1], decimal, 32);
    assert(wcscmp(decimal, L"4294967295") == 0);
    HDC dc = GetDC(h);
    paint(dc);
    DWORD handles = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (int i = 0; i < 80; i++)
    {
        app.theme = i % 8;
        app.applyTheme();
        app.showMenu(true);
        paint(dc);
        app.showMenu(false);
        app.press({26, 240});
        app.move(center(cell(i % 32)));
        paint(dc);
        app.finish(true);
    }
    ReleaseDC(h, dc);
    DWORD after = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    printf("GDI objects: %lu -> %lu\n", handles, after);
    assert(after <= handles + 1);
    assert(!app.pinned());
    app.press(center(buttons[Pin]));
    assert(app.pinned());
    const Word beforeMinimize = app.value;
    app.press(center(buttons[Minimize]));
    assert(IsIconic(h));
    ShowWindow(h, SW_RESTORE);
    assert(!IsIconic(h) && app.value == beforeMinimize);
    SetWindowPos(h, nullptr, 48, 48, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    assert(app.pinned());
    app.press(center(buttons[Pin]));
    assert(!app.pinned() && app.value == beforeMinimize);
    RECT owner{};
    GetWindowRect(h, &owner);
    unsigned corners = 0;
    for (HWND tile = GetTopWindow(nullptr); tile; tile = GetWindow(tile, GW_HWNDNEXT))
    {
        if (GetWindow(tile, GW_OWNER) != h || !(GetWindowLongW(tile, GWL_EXSTYLE) & WS_EX_LAYERED))
            continue;
        RECT bounds{};
        GetWindowRect(tile, &bounds);
        assert(IsWindowVisible(tile));
        assert(bounds.left == owner.left || bounds.right == owner.right);
        assert(bounds.top == owner.top || bounds.bottom == owner.bottom);
        corners |= 1u << ((bounds.right == owner.right) + 2 * (bounds.bottom == owner.bottom));
    }
    assert(corners == 15);
    DestroyWindow(h);
    puts("Passed 4096 drag ranges, click, cancel, parsing, shift, controls and 80 theme/paint cycles.");
    return 0;
}
