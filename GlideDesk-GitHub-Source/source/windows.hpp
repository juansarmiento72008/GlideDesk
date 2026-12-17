#pragma once
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0a00
#define WINVER 0x0a00
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <initguid.h>
#include <knownfolders.h>
#include <uiautomation.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <winhttp.h>
#include <commctrl.h>
#include <mmsystem.h>
#include <wtsapi32.h>
#include <thread>
#include <atomic>
#include <deque>
#include "voice.hpp"
inline string utf8(const S &s) {
    if (s.empty())
        return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    string r(n, '\0');
    if (n)
        WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), r.data(), n, nullptr, nullptr);
    return r;
}
inline S wide(const string &s) {
    if (s.empty())
        return {};
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), (int)s.size(), nullptr, 0);
    S r(n, 0);
    if (n)
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), (int)s.size(), r.data(), n);
    return r;
}
inline S titleOf(HWND w) {
    wchar_t txt[400]{};
    if (w)
        GetWindowTextW(w, txt, 400);
    return txt;
}
inline S classOf(HWND w) {
    wchar_t txt[128]{};
    if (w)
        GetClassNameW(w, txt, 128);
    return txt;
}
inline S fileOf(HWND w) {
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h)
        return L"";
    wchar_t path[2048]{};
    DWORD n = 2048;
    BOOL ok = QueryFullProcessImageNameW(h, 0, path, &n);
    CloseHandle(h);
    if (!ok)
        return {};
    S p = path;
    return norm(p.substr(p.find_last_of(L"\\/") + 1));
}
inline HWND focusOf(HWND top) {
    GUITHREADINFO g{sizeof(g)};
    return top && GetGUIThreadInfo(GetWindowThreadProcessId(top, nullptr), &g) ? g.hwndFocus : nullptr;
}
inline bool restricted(HWND w) {
    if (!w || !IsWindow(w))
        return true;
    S c = norm(classOf(w)), app = fileOf(w);
    if (app.empty() ||
        is(app, L"cmd.exe powershell.exe pwsh.exe windowsterminal.exe conhost.exe wt.exe regedit.exe "
                L"powershell_ise.exe runas.exe credentialuibroker.exe consent.exe taskmgr.exe "
                L"wscript.exe cscript.exe bash.exe mintty.exe wsl.exe mmc.exe "
                L"systemsettings.exe securityhealthsystray.exe sechealthui.exe mshta.exe "
                L"control.exe rundll32.exe") ||
        has(c, L"consolewindow") || has(c, L"cascadia_hosting") || has(c, L"credential"))
        return true;
    if (c == L"#32770" && norm(titleOf(w)) == L"run")
        return true;
    auto f = focusOf(w);
    S fc = norm(classOf(f));
    return (has(fc, L"edit") && (GetWindowLongPtrW(f, GWL_STYLE) & ES_PASSWORD)) || has(fc, L"password");
}
inline POINT cursor() {
    POINT p{};
    GetCursorPos(&p);
    return p;
}
inline Box bounds(HWND w) {
    RECT r{};
    GetWindowRect(w, &r);
    return {int(r.left), int(r.top), int(r.right - r.left), int(r.bottom - r.top)};
}
inline Box display(HMONITOR h, bool work = false) {
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(h, &mi);
    auto r = work ? mi.rcWork : mi.rcMonitor;
    return {int(r.left), int(r.top), int(r.right - r.left), int(r.bottom - r.top)};
}
inline BOOL CALLBACK enumScreen(HMONITOR h, HDC, LPRECT, LPARAM param) {
    ((vector<HMONITOR> *)param)->push_back(h);
    return TRUE;
}
inline HMONITOR following(HMONITOR h) {
    vector<HMONITOR> screens;
    EnumDisplayMonitors(nullptr, nullptr, enumScreen, (LPARAM)&screens);
    if (screens.empty())
        return h;
    auto f = std::find(screens.begin(), screens.end(), h);
    return f == screens.end() || ++f == screens.end() ? screens.front() : *f;
}
inline HWND rootAt(POINT p) { return GetAncestor(WindowFromPoint(p), GA_ROOT); }
inline bool modified() {
    for (auto k : {VK_MENU, VK_LWIN, VK_RWIN, VK_CONTROL, VK_SHIFT, VK_LBUTTON, VK_RBUTTON})
        if (GetAsyncKeyState(k) & 0x8000)
            return true;
    return false;
}
inline bool input(vector<INPUT> &a) {
    return !a.empty() && SendInput((UINT)a.size(), a.data(), sizeof(INPUT)) == a.size();
}
inline INPUT key(WORD c, bool up, bool unicode = false) {
    INPUT a{};
    a.type = INPUT_KEYBOARD;
    if (unicode) {
        a.ki.wScan = c;
        a.ki.dwFlags = KEYEVENTF_UNICODE;
    } else {
        a.ki.wVk = c;
        if ((c >= VK_PRIOR && c <= VK_DOWN) || c == VK_LWIN || c >= VK_VOLUME_MUTE)
            a.ki.dwFlags = KEYEVENTF_EXTENDEDKEY;
    }
    if (up)
        a.ki.dwFlags |= KEYEVENTF_KEYUP;
    return a;
}
inline bool chord(const vector<WORD> &keys) {
    vector<INPUT> a;
    for (auto c : keys)
        a.push_back(key(c, false));
    for (auto i = keys.rbegin(); i != keys.rend(); ++i)
        a.push_back(key(*i, true));
    return input(a);
}
inline bool typeText(const S &text) {
    vector<INPUT> a;
    if (text.size() > 420)
        return false;
    for (auto ch : text) {
        if (ch < 32 || ch == 127)
            return false;
        a.push_back(key(ch, false, true));
        a.push_back(key(ch, true, true));
    }
    return input(a);
}
inline INPUT mouse(DWORD flag, int data = 0) {
    INPUT a{};
    a.type = INPUT_MOUSE;
    a.mi.dwFlags = flag;
    a.mi.mouseData = (DWORD)data;
    return a;
}
inline bool mouseAct(S op, POINT first, POINT last) {
    if (!SetCursorPos((int)first.x, (int)first.y))
        return false;
    vector<INPUT> a;
    if (op == L"drag") {
        int l = GetSystemMetrics(SM_XVIRTUALSCREEN), t = GetSystemMetrics(SM_YVIRTUALSCREEN);
        int w = std::max(1, GetSystemMetrics(SM_CXVIRTUALSCREEN) - 1),
            h = std::max(1, GetSystemMetrics(SM_CYVIRTUALSCREEN) - 1);
        a.push_back(mouse(MOUSEEVENTF_LEFTDOWN));
        for (int i = 1; i <= 20; i++) {
            INPUT m = mouse(MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK);
            m.mi.dx = LONG((first.x + (last.x - first.x) * i / 20.0 - l) * 65535.0 / w);
            m.mi.dy = LONG((first.y + (last.y - first.y) * i / 20.0 - t) * 65535.0 / h);
            a.push_back(m);
        }
        a.push_back(mouse(MOUSEEVENTF_LEFTUP));
    } else {
        for (int i = 0; i < (op == L"double" ? 2 : 1); i++) {
            a.push_back(mouse(op == L"right" ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_LEFTDOWN));
            a.push_back(mouse(op == L"right" ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_LEFTUP));
        }
    }
    bool ok = input(a);
    if (!ok) {
        vector<INPUT> release{mouse(op == L"right" ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_LEFTUP)};
        input(release);
    }
    return ok;
}
inline const std::map<S, vector<WORD>> &shortcuts() {
    static const std::map<S, vector<WORD>> keys = {{L"newtab", {VK_CONTROL, 'T'}},
                                                   {L"closetab", {VK_CONTROL, 'W'}},
                                                   {L"restoretab", {VK_CONTROL, VK_SHIFT, 'T'}},
                                                   {L"nexttab", {VK_CONTROL, VK_TAB}},
                                                   {L"prevtab", {VK_CONTROL, VK_SHIFT, VK_TAB}},
                                                   {L"address", {VK_CONTROL, 'L'}},
                                                   {L"back", {VK_MENU, VK_LEFT}},
                                                   {L"forward", {VK_MENU, VK_RIGHT}},
                                                   {L"refresh", {VK_F5}},
                                                   {L"zoomin", {VK_CONTROL, VK_OEM_PLUS}},
                                                   {L"zoomout", {VK_CONTROL, VK_OEM_MINUS}},
                                                   {L"zoomreset", {VK_CONTROL, '0'}},
                                                   {L"switch", {VK_MENU, VK_TAB}},
                                                   {L"desktop", {VK_LWIN, 'D'}},
                                                   {L"left", {VK_LWIN, VK_LEFT}},
                                                   {L"snapright", {VK_LWIN, VK_RIGHT}},
                                                   {L"close", {VK_MENU, VK_F4}},
                                                   {L"fullscreen", {VK_F11}},
                                                   {L"top", {VK_CONTROL, VK_HOME}},
                                                   {L"bottom", {VK_CONTROL, VK_END}},
                                                   {L"pagedown", {VK_NEXT}},
                                                   {L"pageup", {VK_PRIOR}},
                                                   {L"louder", {VK_VOLUME_UP}},
                                                   {L"quieter", {VK_VOLUME_DOWN}},
                                                   {L"mute", {VK_VOLUME_MUTE}},
                                                   {L"media", {VK_MEDIA_PLAY_PAUSE}},
                                                   {L"nextsong", {VK_MEDIA_NEXT_TRACK}},
                                                   {L"prevsong", {VK_MEDIA_PREV_TRACK}},
                                                   {L"select", {VK_CONTROL, 'A'}},
                                                   {L"copy", {VK_CONTROL, 'C'}},
                                                   {L"paste", {VK_CONTROL, 'V'}},
                                                   {L"undo", {VK_CONTROL, 'Z'}},
                                                   {L"redo", {VK_CONTROL, 'Y'}},
                                                   {L"save", {VK_CONTROL, 'S'}},
                                                   {L"enter", {VK_RETURN}},
                                                   {L"escape", {VK_ESCAPE}},
                                                   {L"space", {VK_SPACE}},
                                                   {L"tab", {VK_TAB}},
                                                   {L"shifttab", {VK_SHIFT, VK_TAB}},
                                                   {L"bksp", {VK_BACK}},
                                                   {L"arrowup", {VK_UP}},
                                                   {L"arrowdown", {VK_DOWN}},
                                                   {L"arrowleft", {VK_LEFT}},
                                                   {L"arrowright", {VK_RIGHT}},
                                                   {L"home", {VK_HOME}},
                                                   {L"end", {VK_END}},
                                                   {L"bold", {VK_CONTROL, 'B'}},
                                                   {L"italic", {VK_CONTROL, 'I'}},
                                                   {L"underline", {VK_CONTROL, 'U'}},
                                                   {L"taskview", {VK_LWIN, VK_TAB}},
                                                   {L"start", {VK_LWIN}},
                                                   {L"notifications", {VK_LWIN, 'N'}}};
    return keys;
}
inline S known(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    S r;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) && p)
        r = p;
    CoTaskMemFree(p);
    return r;
}
inline bool exists(const S &path) {
    return !path.empty() && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}
inline bool launchFile(const S &file) {
    if (file.empty())
        return false;
    return (INT_PTR)ShellExecuteW(nullptr, L"open", file.c_str(), nullptr, nullptr, SW_SHOWNORMAL) > 32;
}
inline S appPath(const S &exe) {
    for (HKEY h : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE})
        for (DWORD wow : {(DWORD)RRF_SUBKEY_WOW6464KEY, (DWORD)RRF_SUBKEY_WOW6432KEY}) {
            wchar_t buf[2048]{};
            DWORD size = sizeof(buf);
            S k = L"Software\\Microsoft\\Windows\\CurrentVersion\\App Paths\\" + exe;
            if (RegGetValueW(h, k.c_str(), nullptr, RRF_RT_REG_SZ | wow, nullptr, buf, &size) !=
                ERROR_SUCCESS)
                continue;
            S p = buf;
            if (p.size() > 2 && p.front() == '"' && p.back() == '"')
                p = p.substr(1, p.size() - 2);
            if (p.size() > 3 && p[1] == ':' && norm(p.substr(p.find_last_of(L"\\/") + 1)) == exe &&
                exists(p))
                return p;
        }
    return {};
}
template <class T> struct Com {
    T *p = nullptr;
    Com() = default;
    Com(const Com &) = delete;
    Com &operator=(const Com &) = delete;
    ~Com() {
        if (p)
            p->Release();
    }
    T *operator->() const { return p; }
    explicit operator bool() const { return p != nullptr; }
};
inline void indexLinks(const S &dir, Words &index, int depth = 0) {
    if (dir.empty() || depth > 5 || index.size() > 2000)
        return;
    WIN32_FIND_DATAW f{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do {
        S name = f.cFileName, path = dir + L"\\" + name;
        if (name.empty() || name[0] == L'.' || (f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
            continue;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            indexLinks(path, index, depth + 1);
            continue;
        }
        if (name.size() <= 4 || norm(name.substr(name.size() - 4)) != L".lnk")
            continue;
        name = norm(name.substr(0, name.size() - 4));
        if (dangerousApp(name))
            continue;
        auto k = compact(name);
        if (!index.count(k))
            index[k] = path;
    } while (FindNextFileW(h, &f));
    FindClose(h);
}
inline S checkedShortcut(const S &name, const Words &index) {
    auto it = index.find(compact(name));
    if (it == index.end() || !legalApp(name))
        return {};
    Com<IShellLinkW> link;
    Com<IPersistFile> pf;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW,
                                (void **)&link.p)) ||
        FAILED(link->QueryInterface(IID_IPersistFile, (void **)&pf.p)) ||
        FAILED(pf->Load(it->second.c_str(), STGM_READ)))
        return {};
    wchar_t path[2048]{}, args[2048]{};
    if (link->GetPath(path, 2048, nullptr, SLGP_RAWPATH) != S_OK ||
        FAILED(link->GetArguments(args, 2048)) || args[0])
        return {};
    S p = path, b = norm(p.substr(p.find_last_of(L"\\/") + 1));
    if (p.size() < 5 || p[1] != L':' || b.size() < 5 || b.substr(b.size() - 4) != L".exe" ||
        dangerousApp(b) || !exists(p))
        return {};
    return p;
}
inline S resolve(const Step &a, const Words &links) {
    if (a.op == L"search")
        return L"https://www.google.com/search?q=" + urlQuote(utf8(a.arg));
    if (a.op == L"launch")
        return checkedShortcut(a.arg, links);
    S id = a.arg;
    static const Words addresses = {{L"settings", L"ms-settings:"},
                                    {L"microphone", L"ms-settings:privacy-microphone"},
                                    {L"sound", L"ms-settings:sound"},
                                    {L"display", L"ms-settings:display"},
                                    {L"access", L"ms-settings:easeofaccess-speechrecognition"},
                                    {L"browser", L"https://www.google.com/"},
                                    {L"google", L"https://www.google.com/"},
                                    {L"youtube", L"https://www.youtube.com/"},
                                    {L"drive", L"https://drive.google.com/"},
                                    {L"gmail", L"https://mail.google.com/"},
                                    {L"chatgpt", L"https://chatgpt.com/"},
                                    {L"wikipedia", L"https://www.wikipedia.org/"}};
    if (addresses.count(id))
        return addresses.at(id);
    if (id == L"downloads")
        return known(FOLDERID_Downloads);
    if (id == L"documents")
        return known(FOLDERID_Documents);
    if (id == L"pictures")
        return known(FOLDERID_Pictures);
    if (id == L"explorer")
        return known(FOLDERID_Windows) + L"\\explorer.exe";
    static const Words builtin = {
        {L"notepad", L"notepad.exe"}, {L"calculator", L"calc.exe"}, {L"paint", L"mspaint.exe"}};
    if (builtin.count(id)) {
        S path = known(FOLDERID_System) + L"\\" + builtin.at(id);
        if (exists(path))
            return path;
    }
    static const Words registered = {
        {L"chrome", L"chrome.exe"},   {L"edge", L"msedge.exe"},     {L"firefox", L"firefox.exe"},
        {L"word", L"winword.exe"},    {L"excel", L"excel.exe"},     {L"powerpoint", L"powerpnt.exe"},
        {L"outlook", L"outlook.exe"}, {L"teams", L"ms-teams.exe"},  {L"spotify", L"spotify.exe"},
        {L"steam", L"steam.exe"},     {L"discord", L"discord.exe"}, {L"paint", L"mspaint.exe"}};
    if (registered.count(id)) {
        S p = appPath(registered.at(id));
        if (!p.empty())
            return p;
    }
    return checkedShortcut(id, links);
}
struct Finder {
    S name;
    HWND skip;
    vector<HWND> matches;
};
inline BOOL CALLBACK findApp(HWND h, LPARAM p) {
    Finder &f = *(Finder *)p;
    if (!IsWindowVisible(h) || h == f.skip || GetWindow(h, GW_OWNER) || !GetWindowTextLengthW(h))
        return TRUE;
    DWORD cloaked = 0;
    DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));
    if (cloaked)
        return TRUE;
    if (has(compact(titleOf(h)), f.name) || has(compact(fileOf(h)), f.name))
        f.matches.push_back(h);
    return TRUE;
}
inline bool switchTo(S name, HWND skip) {
    Finder f{compact(name), skip, {}};
    if (f.name.size() < 2)
        return false;
    EnumWindows(findApp, (LPARAM)&f);
    if (f.matches.size() != 1)
        return false;
    HWND h = f.matches.front();
    if (IsIconic(h))
        ShowWindowAsync(h, SW_RESTORE);
    return SetForegroundWindow(h) != 0;
}
// Query the foreground application's accessibility tree on a dedicated MTA thread.
// Names of edit fields and passwords are never copied into the returned list.
inline vector<Item> controls(HWND hwnd) {
    vector<Item> out;
    Com<IUIAutomation> ui;
    Com<IUIAutomationElement> root;
    Com<IUIAutomationCacheRequest> req;
    Com<IUIAutomationCondition> condition;
    Com<IUIAutomationElementArray> all;
    if (!hwnd ||
        FAILED(CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER, IID_IUIAutomation,
                                (void **)&ui.p)) ||
        FAILED(ui->ElementFromHandle(hwnd, &root.p)) || !root || FAILED(ui->CreateCacheRequest(&req.p)))
        return {};
    for (auto id : {UIA_NamePropertyId, UIA_BoundingRectanglePropertyId, UIA_ControlTypePropertyId,
                    UIA_IsPasswordPropertyId, UIA_IsEnabledPropertyId, UIA_IsOffscreenPropertyId})
        if (FAILED(req->AddProperty(id)))
            return {};
    VARIANT yes{};
    yes.vt = VT_BOOL;
    yes.boolVal = VARIANT_TRUE;
    if (FAILED(ui->CreatePropertyCondition(UIA_IsControlElementPropertyId, yes, &condition.p)) ||
        FAILED(root->FindAllBuildCache(TreeScope_Descendants, condition.p, req.p, &all.p)) || !all)
        return {};
    int count = 0;
    all->get_Length(&count);
    Box frame = bounds(hwnd);
    for (int i = 0; i < std::min(count, 4000) && out.size() < 99; i++) {
        Com<IUIAutomationElement> el;
        if (FAILED(all->GetElement(i, &el.p)) || !el)
            continue;
        int role = 0;
        if (FAILED(el->get_CachedControlType(&role)))
            continue;
        switch (role) {
        case UIA_ButtonControlTypeId:
        case UIA_CheckBoxControlTypeId:
        case UIA_ComboBoxControlTypeId:
        case UIA_EditControlTypeId:
        case UIA_HyperlinkControlTypeId:
        case UIA_ListItemControlTypeId:
        case UIA_MenuItemControlTypeId:
        case UIA_RadioButtonControlTypeId:
        case UIA_TabItemControlTypeId:
        case UIA_TreeItemControlTypeId:
        case UIA_SplitButtonControlTypeId:
        case UIA_SliderControlTypeId:
            break;
        default:
            continue;
        }
        BOOL pass = TRUE, off = TRUE, on = FALSE;
        RECT r{};
        if (FAILED(el->get_CachedIsPassword(&pass)) || pass || FAILED(el->get_CachedIsOffscreen(&off)) ||
            off || FAILED(el->get_CachedIsEnabled(&on)) || !on ||
            FAILED(el->get_CachedBoundingRectangle(&r)))
            continue;
        Box b{int(r.left), int(r.top), int(r.right - r.left), int(r.bottom - r.top)};
        if (b.w < 6 || b.h < 6 || !frame.contains(b.cx(), b.cy()) ||
            !MonitorFromPoint({b.cx(), b.cy()}, MONITOR_DEFAULTTONULL))
            continue;
        bool dup = false;
        for (auto &item : out)
            if (abs(item.box.cx() - b.cx()) < 6 && abs(item.box.cy() - b.cy()) < 6)
                dup = true;
        if (dup)
            continue;
        S name = L"";
        if (role == UIA_EditControlTypeId)
            name = L"Text field";
        else {
            BSTR v = nullptr;
            if (SUCCEEDED(el->get_CachedName(&v)) && v)
                name = shorten(norm(v), 72);
            SysFreeString(v);
        }
        if (name.empty())
            name = L"Control";
        out.push_back({name, b, role});
    }
    return out;
}
