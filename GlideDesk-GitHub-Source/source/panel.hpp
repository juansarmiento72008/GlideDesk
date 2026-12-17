#pragma once
#include "workers.hpp"
enum Area {
    NONE,
    START,
    TEST,
    TYPE,
    RUN,
    YES,
    NO,
    COMPACT,
    QUIT,
    COMMANDS,
    OPTIONS,
    GUIDE,
    DIRECT,
    SMARTOPT,
    MICSET,
    VOICESET
};
struct Button {
    Box box;
    Area id;
};
enum Layer { CLEAR, GRID, LABELS, RING };
struct Review {
    Step step;
    S description;
    HWND window{}, focus{};
    POINT point{}, destination{};
    long long until = 0;
    S targetTitle;
    bool ai = false;
    Box rect;
};
struct State {
    HWND panel{}, glass{}, entry{};
    HINSTANCE instance{};
    HFONT editorFont{};
    float dpi = 1.f;
    int width = 466, height = 0, hover = -1, level = 0;
    long long idle = 0, ends = 0, scanEnds = 0, next = 0, waitUntil = 0;
    int latency = -1;
    S hot = L"Ctrl + Space";
    bool hasStop = true, ready = false, practice = false, mini = false, options = false, typing = false,
         busy = false, mark = false;
    S headline = L"Ready when you are", sub = L"Try Practice to check your microphone first.", partial,
      last;
    HWND prev{}, markedWindow{}, layerTarget{}, scanTarget{}, origin{}, waitFor{};
    S expectApp, aiGoal;
    int aiBudget = 0;
    Step scanStep;
    Review review;
    HMONITOR screen{};
    Box region{}, targetBox{};
    POINT anchor{};
    Layer layer = CLEAR;
    vector<Item> items;
    std::deque<Step> queue;
    vector<Button> buttons;
    Words links;
    int px(int v) const { return int(std::round(v * dpi)); }
    bool reviewing() const { return bool(review.step); }
    int extra() const { return reviewing() ? 136 : typing ? 58 : 0; }
    int desired() const { return 192 + extra() + (mini ? 0 : 232); }
    int hit(int x, int y) {
        for (auto &b : buttons)
            if (b.box.contains((int)(x / dpi), (int)(y / dpi)))
                return b.id;
        return NONE;
    }
    void invalidate() { InvalidateRect(panel, nullptr, FALSE); }
    void message(S h, S detail = L"") {
        headline = std::move(h);
        sub = std::move(detail);
        partial.clear();
        invalidate();
    }
    void resize(bool initial = false) {
        int old = height;
        height = desired();
        int w = px(width), h = px(height);
        auto work = display(MonitorFromWindow(panel, MONITOR_DEFAULTTONEAREST), true);
        auto b = bounds(panel);
        int left = initial ? work.x + work.w - w - px(24) : b.x;
        int top = initial ? work.y + px(36) : b.y;
        if (!initial && b.y + px(old) > work.y + work.h - px(50))
            top = b.y + px(old - height);
        left = std::clamp(left, work.x, std::max(work.x, work.x + work.w - w));
        top = std::clamp(top, work.y, std::max(work.y, work.y + work.h - h));
        SetWindowPos(panel, HWND_TOPMOST, left, top, w, h, SWP_NOACTIVATE);
        if (entry)
            SetWindowPos(entry, nullptr, px(24), px(192), px(305), px(30),
                         SWP_NOACTIVATE | SWP_NOZORDER);
        invalidate();
    }
    void clearLayer() {
        layer = CLEAR;
        items.clear();
        layerTarget = nullptr;
        ends = 0;
        if (glass)
            ShowWindow(glass, SW_HIDE);
    }
    void overlay(Layer mode, Box area, HWND target, long long duration) {
        layer = mode;
        region = area;
        layerTarget = target;
        targetBox = target ? bounds(target) : Box{};
        ends = nowMs() + duration;
        auto desk = Box{GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN),
                        GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_CYVIRTUALSCREEN)};
        SetWindowPos(glass, HWND_TOPMOST, desk.x, desk.y, desk.w, desk.h,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
        SetWindowPos(panel, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        InvalidateRect(glass, nullptr, TRUE);
        UpdateWindow(glass);
    }
};
inline State a;
constexpr COLORREF bg = RGB(19, 24, 33), tile = RGB(30, 37, 49), ink = RGB(243, 247, 251),
                   dim = RGB(165, 180, 198), mint = RGB(108, 238, 200), low = RGB(37, 67, 64),
                   edge = RGB(54, 64, 78), peach = RGB(255, 189, 142), warn = RGB(255, 150, 150);
struct Draw {
    HDC dc;
    float scale;
    int p(int v) const { return int(std::round(v * scale)); }
    void rect(int x, int y, int w, int h, COLORREF color, int r = 0, COLORREF stroke = CLR_INVALID,
              int thick = 1) {
        HBRUSH b = color == CLR_INVALID ? (HBRUSH)GetStockObject(NULL_BRUSH) : CreateSolidBrush(color);
        HPEN pen = stroke == CLR_INVALID ? (HPEN)GetStockObject(NULL_PEN)
                                         : CreatePen(PS_SOLID, std::max(1, p(thick)), stroke);
        auto old = SelectObject(dc, b), op = SelectObject(dc, pen);
        RoundRect(dc, p(x), p(y), p(x + w) + 1, p(y + h) + 1, p(r * 2), p(r * 2));
        SelectObject(dc, old);
        SelectObject(dc, op);
        if (stroke != CLR_INVALID)
            DeleteObject(pen);
        if (color != CLR_INVALID)
            DeleteObject(b);
    }
    void line(int x, int y, int x2, int y2, COLORREF color, int size = 1) {
        HPEN pen = CreatePen(PS_SOLID, std::max(1, p(size)), color);
        auto old = SelectObject(dc, pen);
        MoveToEx(dc, p(x), p(y), nullptr);
        LineTo(dc, p(x2), p(y2));
        SelectObject(dc, old);
        DeleteObject(pen);
    }
    void label(int x, int y, int w, int h, S s, int size, COLORREF color, int weight = 400,
               UINT format = DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS) {
        HFONT f = CreateFontW(-p(size), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH,
                              L"Segoe UI");
        auto old = SelectObject(dc, f);
        SetTextColor(dc, color);
        SetBkMode(dc, TRANSPARENT);
        RECT r{p(x), p(y), p(x + w), p(y + h)};
        DrawTextW(dc, s.c_str(), int(s.size()), &r, format | DT_NOPREFIX);
        SelectObject(dc, old);
        DeleteObject(f);
    }
    void center(int x, int y, int w, int h, S s, int size, COLORREF color, int weight = 600) {
        label(x, y, w, h, s, size, color, weight,
              DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
    }
    void button(Area id, int x, int y, int w, int h, S s, COLORREF fill = tile, COLORREF color = ink,
                int size = 14) {
        a.buttons.push_back({{x, y, w, h}, id});
        bool hover = a.hover == id;
        rect(x, y, w, h, fill, 9, hover ? (fill == mint ? RGB(255, 255, 255) : mint) : CLR_INVALID);
        center(x + 2, y, w - 4, h, s, size, color);
    }
    void bars(int x, int y, int level, COLORREF color) {
        for (int i = 0; i < 5; i++) {
            int base[] = {9, 17, 26, 15, 8};
            int h =
                base[i] +
                (level ? int(7 * std::sin(0.012 * nowMs() + i * 1.8) * std::min(1.0, level / 35.0)) : 0);
            h = std::clamp(h, 4, 32);
            rect(x + 6 * i, y - h / 2, 4, h, color, 2);
        }
    }
};
struct Surface {
    HDC dst, mem;
    HBITMAP bmp;
    HGDIOBJ prior;
    int w, h;
    Surface(HDC dc, HWND wnd) : dst(dc) {
        RECT r;
        GetClientRect(wnd, &r);
        w = r.right;
        h = r.bottom;
        mem = CreateCompatibleDC(dc);
        bmp = CreateCompatibleBitmap(dc, w, h);
        prior = SelectObject(mem, bmp);
    }
    ~Surface() {
        BitBlt(dst, 0, 0, w, h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, prior);
        DeleteObject(bmp);
        DeleteDC(mem);
    }
};
inline void drawPanel(HDC dc) {
    Surface s(dc, a.panel);
    Draw g{s.mem, a.dpi};
    auto &b = bus();
    a.buttons.clear();
    g.rect(0, 0, a.width, a.height, bg);
    auto accent = a.practice ? peach : mint;
    g.bars(20, 27, b.mic ? a.level : 0, accent);
    g.label(60, 9, 142, 34, L"Glide Desk", 20, ink, 650);
    S status = !b.mic       ? L"MIC OFF"
               : !a.ready   ? L"STARTING"
               : a.practice ? L"PRACTICE"
               : b.direct   ? L"DIRECT"
                            : L"LISTENING";
    g.rect(222, 14, 130, 26, b.mic ? (a.practice ? RGB(78, 53, 42) : low) : tile, 13);
    g.rect(235, 24, 7, 7, b.mic ? accent : dim, 4);
    g.center(247, 14, 96, 26, status, 12, b.mic ? accent : dim);
    g.button(COMPACT, 367, 9, 36, 35, a.mini ? L"+" : L"−", bg, dim, 21);
    g.button(QUIT, 411, 9, 36, 35, L"×", bg, dim, 21);
    g.rect(16, 54, 434, 76, tile, 12);
    bool part = b.mic && !a.partial.empty() && !a.reviewing();
    S mainText = part ? a.partial : a.headline;
    g.label(30, 62, 402, 29, mainText, mainText.size() > 36 ? 15 : 18, part ? accent : ink, 600);
    S lag = a.latency < 0 ? L"" : to_wstring(a.latency) + L" ms";
    bool showLag = !lag.empty() && a.sub.size() < 50;
    g.label(30, 92, showLag ? 322 : 400, 27, part ? L"Hearing you…" : a.sub, 14, dim);
    if (showLag)
        g.label(353, 92, 81, 27, lag, 13, accent, 600, DT_RIGHT | DT_SINGLELINE | DT_VCENTER);
    g.button(START, 16, 141, 190, 39, b.mic ? L"Stop listening" : L"Start listening",
             b.mic ? warn : mint, bg, 15);
    g.button(TEST, 216, 141, 119, 39, a.practice ? L"Go live" : L"Practice", a.practice ? peach : tile,
             a.practice ? bg : ink);
    g.button(TYPE, 345, 141, 105, 39, a.typing ? L"Dismiss" : L"Type", tile, ink);
    if (a.reviewing()) {
        g.rect(16, 191, 434, 126, RGB(44, 40, 41), 10);
        g.label(29, 197, 402, 48, a.review.description, 15, ink, 600,
                DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS);
        g.label(29, 245, 400, 23,
                b.mic ? L"Click Confirm or say “cancel” within 12 seconds."
                      : L"Check the target, then confirm or cancel.",
                13, peach);
        g.button(NO, 28, 273, 194, 33, L"Cancel", tile, ink);
        g.button(YES, 232, 273, 205, 33, L"Confirm", peach, bg);
    }
    if (a.typing) {
        g.rect(16, 186, 323, 43, tile, 8, mint);
        g.button(RUN, 347, 186, 103, 43, L"Run", mint, bg);
    }
    int y = 192 + a.extra();
    if (a.mini)
        return;
    g.line(16, y, 450, y, edge);
    g.button(COMMANDS, 16, y + 10, 134, 32, L"Commands", a.options ? bg : low, a.options ? dim : mint,
             14);
    g.button(OPTIONS, 158, y + 10, 108, 32, L"Options", a.options ? low : bg, a.options ? mint : dim,
             14);
    g.button(GUIDE, 337, y + 10, 113, 32, L"Full guide  ↗", bg, dim, 14);
    if (!a.options) {
        g.label(21, y + 49, 427, 26,
                b.direct ? L"Direct mode is on. Say a command by itself."
                         : L"Say “computer” before each command.",
                15, ink, 600);
        const wchar_t *rows[][2] = {{L"Open an app", L"“Open calculator”"},
                                    {L"Find controls", L"“Show numbers”  ·  “Click five”"},
                                    {L"Aim anywhere", L"“Show grid”  ·  “Zoom two”"},
                                    {L"Take a break", L"“Stop listening”"}};
        int yy = y + 79;
        for (auto &row : rows) {
            g.label(21, yy, 141, 25, row[0], 14, dim);
            g.label(169, yy, 282, 25, row[1], 14, ink, 500);
            yy += 26;
        }
    } else {
        g.label(21, y + 48, 305, 26, L"Direct mode  ·  skip “computer”", 15, ink, 550);
        g.button(DIRECT, 358, y + 47, 90, 29, b.direct ? L"On" : L"Off", b.direct ? mint : tile,
                 b.direct ? bg : dim);
        g.label(21, y + 84, 322, 26, L"Local AI guidance  ·  requires Ollama", 15, ink, 550);
        g.button(SMARTOPT, 358, y + 83, 90, 29, b.smart ? L"On" : L"Off", b.smart ? mint : tile,
                 b.smart ? bg : dim);
        g.button(MICSET, 18, y + 122, 208, 33, L"Microphone settings", tile, ink, 14);
        g.button(VOICESET, 237, y + 122, 211, 33, L"Windows Voice Access", tile, ink, 14);
        g.label(21, y + 161, 425, 25, L"English (US)   /   Local speech   /   No audio files saved", 13,
                dim);
    }
    g.line(16, y + 193, 450, y + 193, edge);
    g.label(20, y + 196, 242, 30, a.hot.empty() ? L"Use Start to listen" : a.hot + L"   Toggle mic", 13,
            dim, 500);
    g.label(253, y + 196, 195, 30, a.hasStop ? L"Ctrl + Alt + X   Stop" : L"Stop from panel", 13, dim,
            500, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
}
inline void drawGlass(HDC dc) {
    Surface s(dc, a.glass);
    Draw g{s.mem, 1};
    int l = GetSystemMetrics(SM_XVIRTUALSCREEN), t = GetSystemMetrics(SM_YVIRTUALSCREEN);
    g.rect(0, 0, s.w, s.h, RGB(0, 0, 0));
    auto badge = [&](int x, int y, int n) {
        int w = a.px(n >= 10 ? 33 : 26), h = a.px(24);
        x = std::clamp(x - l - w / 2, 0, std::max(0, s.w - w));
        y = std::clamp(y - t - h / 2, 0, std::max(0, s.h - h));
        g.rect(x, y, w, h, mint, h / 3, bg, 2);
        g.center(x, y - 1, w, h, to_wstring(n), a.px(15), bg, 750);
    };
    Box b = a.region;
    if (a.layer == GRID)
        for (int i = 1; i <= 9; i++) {
            auto z = cell(b, i);
            g.rect(z.x - l, z.y - t, z.w, z.h, CLR_INVALID, 1, bg, 4);
            g.rect(z.x - l, z.y - t, z.w, z.h, CLR_INVALID, 1, mint, 2);
            if (z.w > a.px(40) && z.h > a.px(32))
                badge(z.cx(), z.cy(), i);
            else
                g.center(z.x - l, z.y - t, z.w, z.h, to_wstring(i), std::min(a.px(14), z.h), mint, 700);
        }
    if (a.layer == LABELS) {
        int i = 0;
        for (auto &item : a.items) {
            auto z = item.box;
            badge(z.cx(), z.cy(), ++i);
        }
    }
    if (a.layer == RING) {
        int w = std::max(b.w, 28), h = std::max(b.h, 28);
        g.rect(b.cx() - w / 2 - l - 5, b.cy() - h / 2 - t - 5, w + 10, h + 10, CLR_INVALID, 14, bg, 7);
        g.rect(b.cx() - w / 2 - l - 5, b.cy() - h / 2 - t - 5, w + 10, h + 10, CLR_INVALID, 14, peach,
               4);
    }
}
