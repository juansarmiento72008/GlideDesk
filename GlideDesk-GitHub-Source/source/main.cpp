// Glide Desk • native Windows 11 voice controls. Built for x86-64.
#include "actions.hpp"
#include <windowsx.h>
namespace {
void editMode() {
    bool current = a.typing;
    if (current) {
        endType();
        return;
    }
    HWND before = active();
    bool preserve = a.layer == GRID || a.layer == LABELS;
    if (bus().mic)
        stopMic(L"Microphone paused for typing.", L"Start listening again when done.");
    else
        drop(!preserve);
    a.prev = before;
    a.typing = true;
    a.resize();
    ShowWindow(a.entry, SW_SHOW);
    SetForegroundWindow(a.panel);
    SetFocus(a.entry);
    a.message(L"Type a command", L"Press Enter to run or Esc to dismiss.");
}
void runText() {
    if (!a.typing)
        return;
    wchar_t s[510]{};
    GetWindowTextW(a.entry, s, 510);
    HWND expected = a.prev;
    endType();
    if (wcslen(s) == 0)
        return;
    auto p = parse(s);
    if (p && needsTarget(p.steps.front().op) && (!expected || active() != expected)) {
        fail(L"Select the target app, then try again.");
        return;
    }
    dispatch(s, false);
}
void choice(Area what) {
    switch (what) {
    case START:
        toggleVoice();
        break;
    case TEST:
        beginMic(!a.practice);
        break;
    case TYPE:
        editMode();
        break;
    case RUN:
        runText();
        break;
    case YES:
        approve();
        break;
    case NO:
        drop();
        a.message(L"Cancelled", L"No action taken.");
        break;
    case COMPACT:
        a.mini = !a.mini;
        a.resize();
        break;
    case QUIT:
        DestroyWindow(a.panel);
        break;
    case COMMANDS:
        a.options = false;
        a.invalidate();
        break;
    case OPTIONS:
        a.options = true;
        a.invalidate();
        break;
    case GUIDE: {
        stopMic(L"Microphone off", L"Opening the guide locally.");
        wchar_t file[32768]{};
        auto n = GetFullPathNameW(L"Guide.html", 32768, file, nullptr);
        if (!n || n >= 32768 || !exists(file) || !launchFile(file))
            a.message(L"Open Guide.html in the extracted folder.");
        break;
    }
    case DIRECT: {
        stopMic();
        bool on = bus().direct;
        if (!on && MessageBoxW(a.panel,
                               L"Any nearby voice, video or speaker could trigger a command. Use Direct "
                               L"mode only in a quiet place.\n\nTurn it on for this session?",
                               L"Skip the word “computer”?",
                               MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
            return;
        bus().direct = !on;
        a.message(on ? L"Wake word restored" : L"Direct mode enabled",
                  on ? L"Start with “computer” again."
                     : L"Start listening, then say commands without a prefix.");
        break;
    }
    case SMARTOPT: {
        stopMic();
        bool on = bus().smart;
        if (!on && MessageBoxW(a.panel,
                               L"For requests starting with “help me”, send the request and visible "
                               L"control labels to an Ollama server on this PC. Labels may contain "
                               L"personal information. Use only a trusted local model.\n\nEach "
                               L"suggested action needs confirmation. Enable until you quit?",
                               L"Enable local AI guidance?",
                               MB_YESNO | MB_ICONINFORMATION | MB_DEFBUTTON2) != IDYES)
            return;
        bus().smart = !on;
        a.message(on ? L"Local guidance disabled" : L"Local guidance enabled",
                  on ? L"Standard voice commands are still available."
                     : L"Try “computer help me find settings”.");
        break;
    }
    case MICSET:
    case VOICESET: {
        stopMic();
        launchFile(what == MICSET ? L"ms-settings:privacy-microphone"
                                  : L"ms-settings:easeofaccess-speechrecognition");
        break;
    }
    default:
        break;
    }
}
void handleEvents() {
    for (auto &e : bus().take()) {
        if (e.what == INDEXED) {
            a.links = std::move(e.links);
            continue;
        }
        if (e.what == SCAN || e.what == SMART) {
            scanned(e);
            continue;
        }
        if (!live(e.seq))
            continue;
        switch (e.what) {
        case READY:
            a.ready = true;
            a.message(a.practice ? L"Practice · no actions" : L"Listening",
                      bus().direct ? L"Direct mode. Try “open calculator”."
                                   : L"Say “computer, open calculator”.");
            break;
        case FAILMIC:
            stopMic(e.text, L"Check Options for microphone access.");
            break;
        case PARTIAL:
            a.partial = shorten(e.text, 52);
            a.invalidate();
            break;
        case SPOKEN:
            dispatch(e.text, true, e.rejected, e.time);
            break;
        default:
            break;
        }
    }
}
LRESULT CALLBACK editProc(HWND hwnd, UINT m, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (m == WM_KEYDOWN && wp == VK_RETURN) {
        runText();
        return 0;
    }
    if (m == WM_KEYDOWN && wp == VK_ESCAPE) {
        endType();
        a.message(L"Typing dismissed.");
        return 0;
    }
    if (m == WM_CHAR && (wp == VK_RETURN || wp == VK_ESCAPE))
        return 0;
    return DefSubclassProc(hwnd, m, wp, lp);
}
void font() {
    if (a.editorFont)
        DeleteObject(a.editorFont);
    a.editorFont =
        CreateFontW(-a.px(17), 0, 0, 0, 400, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                    CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    SendMessageW(a.entry, WM_SETFONT, (WPARAM)a.editorFont, TRUE);
}
LRESULT CALLBACK glassProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_NCHITTEST)
        return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE)
        return MA_NOACTIVATE;
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        drawGlass(dc);
        EndPaint(h, &ps);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    static bool dragging = false;
    static POINT start{};
    static Box old{};
    static int pressed = NONE;
    switch (m) {
    case WM_MOUSEACTIVATE:
        return a.typing ? MA_ACTIVATE : MA_NOACTIVATE;
    case WM_ERASEBKGND:
        return 1;
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, ink);
        SetBkColor(dc, tile);
        SetDCBrushColor(dc, tile);
        return (LRESULT)GetStockObject(DC_BRUSH);
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        drawPanel(dc);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_DPICHANGED: {
        a.dpi = HIWORD(wp) / 96.0f;
        RECT *r = (RECT *)lp;
        SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOACTIVATE | SWP_NOZORDER);
        if (a.entry) {
            font();
            a.resize();
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        pressed = a.hit(x, y);
        if (pressed == NONE && y < a.px(54)) {
            dragging = true;
            start = cursor();
            old = bounds(h);
        }
        if (dragging || pressed != NONE)
            SetCapture(h);
        return 0;
    }
    case WM_LBUTTONUP: {
        int item = pressed;
        pressed = NONE;
        int over = a.hit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (dragging) {
            dragging = false;
            a.resize();
        }
        ReleaseCapture();
        if (item != NONE && item == over)
            choice((Area)item);
        return 0;
    }
    case WM_CAPTURECHANGED:
        dragging = false;
        pressed = NONE;
        return 0;
    case WM_MOUSEMOVE: {
        if (dragging) {
            POINT p = cursor();
            SetWindowPos(h, nullptr, old.x + p.x - start.x, old.y + p.y - start.y, 0, 0,
                         SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER);
        } else {
            int over = a.hit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            if (over != a.hover) {
                a.hover = over;
                a.invalidate();
            }
            SetCursor(LoadCursorW(nullptr, over == NONE ? IDC_ARROW : IDC_HAND));
            TRACKMOUSEEVENT ev{sizeof(ev), TME_LEAVE, h, 0};
            TrackMouseEvent(&ev);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        a.hover = -1;
        a.invalidate();
        return 0;
    case WM_HOTKEY:
        if (wp == 1)
            toggleVoice();
        else if (wp == 2)
            stopMic();
        return 0;
    case NEW_EVENT:
        handleEvents();
        return 0;
    case WM_TIMER:
        tick();
        return 0;
    case WM_DISPLAYCHANGE:
        drop();
        a.resize();
        return 0;
    case WM_WTSSESSION_CHANGE:
        if (wp == WTS_SESSION_LOCK || wp == WTS_SESSION_LOGOFF || wp == WTS_CONSOLE_DISCONNECT ||
            wp == WTS_REMOTE_DISCONNECT)
            stopMic();
        return 0;
    case WM_POWERBROADCAST:
        if (wp == PBT_APMSUSPEND)
            stopMic();
        return TRUE;
    case WM_ENDSESSION:
        if (wp)
            stopMic();
        return 0;
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    case WM_DESTROY: {
        auto &b = bus();
        b.exit = true;
        b.mic = false;
        ++b.serial;
        ++b.job;
        SetEvent(b.change);
        KillTimer(h, 1);
        UnregisterHotKey(h, 1);
        UnregisterHotKey(h, 2);
        WTSUnRegisterSessionNotification(h);
        if (a.glass)
            DestroyWindow(a.glass);
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcW(h, m, wp, lp);
}
} // namespace
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    static constexpr auto appName = L"Glide Desk";
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32 | LOAD_LIBRARY_SEARCH_APPLICATION_DIR);
    HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\GlideDesk.OneInstance.v1");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxW(nullptr, L"Glide Desk is already running. Look for its floating panel.", appName,
                    MB_OK);
        CloseHandle(mutex);
        return 0;
    }
    wchar_t file[32768]{};
    DWORD n = GetModuleFileNameW(nullptr, file, 32768);
    if (!n || n >= 32768)
        return 1;
    S path = file;
    path = path.substr(0, path.find_last_of(L"\\/"));
    if (!SetCurrentDirectoryW(path.c_str()) || !exists(L"speech\\libvosk.dll") ||
        !exists(L"speech\\model\\am\\final.mdl") || !exists(L"speech\\model\\conf\\model.conf")) {
        MessageBoxW(nullptr,
                    L"Extract the entire ZIP first. Keep the speech folder next to GlideDesk.exe.",
                    appName, MB_ICONINFORMATION);
        return 1;
    }
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX ic{sizeof(ic), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&ic);
    a.instance = instance;
    WNDCLASSEXW wc{sizeof(wc)};
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(101));
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = L"GlideDeskControlWindow";
    wc.lpfnWndProc = proc;
    if (!RegisterClassExW(&wc))
        return 2;
    a.panel =
        CreateWindowExW(WS_EX_TOPMOST | WS_EX_APPWINDOW, wc.lpszClassName, appName,
                        WS_POPUP | WS_CLIPCHILDREN, 0, 0, 466, 424, nullptr, nullptr, instance, nullptr);
    if (!a.panel)
        return 3;
    a.dpi = GetDpiForWindow(a.panel) / 96.f;
    int round = 2;
    DwmSetWindowAttribute(a.panel, (DWMWINDOWATTRIBUTE)33, &round, sizeof(round));
    wc.lpszClassName = L"GlideDeskTargetOverlay";
    wc.lpfnWndProc = glassProc;
    if (!RegisterClassExW(&wc))
        return 4;
    a.glass = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_TRANSPARENT |
                                  WS_EX_TOOLWINDOW,
                              wc.lpszClassName, L"Glide Desk overlay", WS_POPUP, 0, 0, 1, 1, nullptr,
                              nullptr, instance, nullptr);
    if (!a.glass || !SetLayeredWindowAttributes(a.glass, RGB(0, 0, 0), 255, LWA_COLORKEY))
        return 5;
    a.entry = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL | ES_LEFT | WS_TABSTOP, 20, 192,
                              305, 30, a.panel, nullptr, instance, nullptr);
    if (!a.entry)
        return 6;
    SetWindowSubclass(a.entry, editProc, 1, 0);
    font();
    SendMessageW(a.entry, EM_SETLIMITTEXT, 480, 0);
    SendMessageW(a.entry, EM_SETCUEBANNER, TRUE, (LPARAM)L"Try open calculator");
    if (!RegisterHotKey(a.panel, 1, MOD_CONTROL | MOD_NOREPEAT, VK_SPACE)) {
        if (RegisterHotKey(a.panel, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, VK_SPACE))
            a.hot = L"Ctrl + Alt + Space";
        else
            a.hot = L"";
    }
    a.hasStop = RegisterHotKey(a.panel, 2, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'X') != FALSE;
    WTSRegisterSessionNotification(a.panel, NOTIFY_FOR_THIS_SESSION);
    auto &b = bus();
    b.window = a.panel;
    if (!b.change || !SetTimer(a.panel, 1, 60, nullptr))
        return 7;
    a.resize(true);
    ShowWindow(a.panel, SW_SHOWNOACTIVATE);
    UpdateWindow(a.panel);
    std::thread sound(audioThread);
    std::thread(indexThread).detach();
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    b.exit = true;
    SetEvent(b.change);
    sound.join();
    CloseHandle(b.change);
    if (a.editorFont)
        DeleteObject(a.editorFont);
    if (mutex)
        CloseHandle(mutex);
    if (SUCCEEDED(co))
        CoUninitialize();
    return 0;
}
