// Glide Desk | command language shared by the Windows client and the tests.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cwctype>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <utility>
#include <memory>
#include <chrono>
#define JSON_NOEXCEPTION
#include <nlohmann/json.hpp>
using std::string;
using std::to_wstring;
using std::vector;
using std::wstring;
using J = nlohmann::json;
using S = wstring;
using Words = std::map<S, S>;
using Clock = std::chrono::steady_clock;
inline long long nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch())
        .count();
}
inline S norm(const S &in) {
    S s;
    bool sep = false;
    for (auto c : in) {
        if (iswspace(c)) {
            sep = !s.empty();
            continue;
        }
        if (sep)
            s += L' ';
        sep = false;
        s += towlower(c);
    }
    return s;
}
inline bool starts(const S &s, const S &p) { return s.compare(0, p.size(), p) == 0; }
inline bool has(const S &s, const S &p) { return s.find(p) != S::npos; }
inline S shorten(S s, size_t n) {
    if (s.size() > n)
        s = s.substr(0, n - 1) + L"…";
    return s;
}
inline S compact(S s) {
    S t;
    for (auto c : norm(s))
        if (iswalnum(c))
            t += c;
    return t;
}
inline S words(int i) {
    static const wchar_t *units[] = {L"zero",    L"one",     L"two",       L"three",    L"four",
                                     L"five",    L"six",     L"seven",     L"eight",    L"nine",
                                     L"ten",     L"eleven",  L"twelve",    L"thirteen", L"fourteen",
                                     L"fifteen", L"sixteen", L"seventeen", L"eighteen", L"nineteen"};
    static const wchar_t *tens[] = {L"",      L"",      L"twenty",  L"thirty", L"forty",
                                    L"fifty", L"sixty", L"seventy", L"eighty", L"ninety"};
    if (i < 0 || i > 99)
        return L"";
    if (i < 20)
        return units[i];
    return S(tens[i / 10]) + (i % 10 ? S(L" ") + units[i % 10] : S());
}
inline int number(const S &s) {
    static const auto nums = []() {
        std::map<S, int> m;
        for (int i = 1; i <= 99; i++) {
            m[words(i)] = i;
            m[to_wstring(i)] = i;
        }
        return m;
    }();
    auto it = nums.find(s);
    return it == nums.end() ? 0 : it->second;
}
inline const Words &fixed() {
    static Words m = {{L"stop listening", L"stop"},
                      {L"microphone off", L"stop"},
                      {L"stop", L"stop"},
                      {L"cancel", L"cancel"},
                      {L"never mind", L"cancel"},
                      {L"confirm", L"confirm"},
                      {L"show help", L"help"},
                      {L"show commands", L"help"},
                      {L"hide help", L"compact"},
                      {L"compact mode", L"compact"},
                      {L"show grid", L"grid"},
                      {L"show the grid", L"grid"},
                      {L"mouse grid", L"grid"},
                      {L"zoom out grid", L"grid"},
                      {L"show numbers", L"numbers"},
                      {L"show the numbers", L"numbers"},
                      {L"number the buttons", L"numbers"},
                      {L"hide grid", L"hide"},
                      {L"hide numbers", L"hide"},
                      {L"hide overlay", L"hide"},
                      {L"next screen", L"monitor"},
                      {L"switch screen", L"monitor"},
                      {L"click", L"click"},
                      {L"click here", L"click"},
                      {L"double click", L"double"},
                      {L"right click", L"right"},
                      {L"mark here", L"mark"},
                      {L"drag here", L"drag"},
                      {L"highlight mouse", L"highlight"},
                      {L"scroll up", L"up"},
                      {L"scroll down", L"down"},
                      {L"scroll left", L"scrollleft"},
                      {L"scroll right", L"scrollright"},
                      {L"scroll to the top", L"top"},
                      {L"go to top", L"top"},
                      {L"scroll to the bottom", L"bottom"},
                      {L"go to bottom", L"bottom"},
                      {L"next page", L"pagedown"},
                      {L"previous page", L"pageup"},
                      {L"page up", L"pageup"},
                      {L"page down", L"pagedown"},
                      {L"new tab", L"newtab"},
                      {L"open a new tab", L"newtab"},
                      {L"open new tab", L"newtab"},
                      {L"close tab", L"closetab"},
                      {L"close this tab", L"closetab"},
                      {L"restore tab", L"restoretab"},
                      {L"reopen tab", L"restoretab"},
                      {L"next tab", L"nexttab"},
                      {L"previous tab", L"prevtab"},
                      {L"address bar", L"address"},
                      {L"go back", L"back"},
                      {L"go forward", L"forward"},
                      {L"refresh", L"refresh"},
                      {L"zoom in", L"zoomin"},
                      {L"zoom out", L"zoomout"},
                      {L"reset zoom", L"zoomreset"},
                      {L"switch window", L"switch"},
                      {L"switch windows", L"switch"},
                      {L"switch apps", L"switch"},
                      {L"show desktop", L"desktop"},
                      {L"show the desktop", L"desktop"},
                      {L"maximize", L"max"},
                      {L"maximize window", L"max"},
                      {L"maximize this window", L"max"},
                      {L"minimize", L"min"},
                      {L"minimize window", L"min"},
                      {L"restore window", L"restore"},
                      {L"snap left", L"left"},
                      {L"snap right", L"snapright"},
                      {L"close window", L"close"},
                      {L"close this window", L"close"},
                      {L"close this app", L"close"},
                      {L"full screen", L"fullscreen"},
                      {L"exit full screen", L"fullscreen"},
                      {L"volume up", L"louder"},
                      {L"turn up the volume", L"louder"},
                      {L"volume down", L"quieter"},
                      {L"turn down the volume", L"quieter"},
                      {L"mute sound", L"mute"},
                      {L"toggle mute", L"mute"},
                      {L"mute", L"mute"},
                      {L"play music", L"media"},
                      {L"pause music", L"media"},
                      {L"play pause", L"media"},
                      {L"next song", L"nextsong"},
                      {L"previous song", L"prevsong"},
                      {L"select all", L"select"},
                      {L"copy", L"copy"},
                      {L"copy that", L"copy"},
                      {L"paste", L"paste"},
                      {L"paste that", L"paste"},
                      {L"undo", L"undo"},
                      {L"undo that", L"undo"},
                      {L"redo", L"redo"},
                      {L"save", L"save"},
                      {L"save file", L"save"},
                      {L"press enter", L"enter"},
                      {L"press escape", L"escape"},
                      {L"press space", L"space"},
                      {L"press tab", L"tab"},
                      {L"press shift tab", L"shifttab"},
                      {L"press backspace", L"bksp"},
                      {L"press back space", L"bksp"},
                      {L"press up", L"arrowup"},
                      {L"press down", L"arrowdown"},
                      {L"press left", L"arrowleft"},
                      {L"press right", L"arrowright"},
                      {L"press home", L"home"},
                      {L"press end", L"end"},
                      {L"bold", L"bold"},
                      {L"italic", L"italic"},
                      {L"underline", L"underline"},
                      {L"show task view", L"taskview"},
                      {L"open start menu", L"start"},
                      {L"show start menu", L"start"},
                      {L"show notifications", L"notifications"},
                      {L"move left", L"moveleft"},
                      {L"move right", L"moveright"},
                      {L"move up", L"moveup"},
                      {L"move down", L"movedown"}};
    return m;
}
inline const Words &apps() {
    static Words a = {{L"calculator", L"calculator"},
                      {L"the calculator", L"calculator"},
                      {L"notepad", L"notepad"},
                      {L"note pad", L"notepad"},
                      {L"paint", L"paint"},
                      {L"file explorer", L"explorer"},
                      {L"explorer", L"explorer"},
                      {L"files", L"explorer"},
                      {L"downloads", L"downloads"},
                      {L"my downloads", L"downloads"},
                      {L"documents", L"documents"},
                      {L"my documents", L"documents"},
                      {L"pictures", L"pictures"},
                      {L"settings", L"settings"},
                      {L"windows settings", L"settings"},
                      {L"microphone settings", L"microphone"},
                      {L"sound settings", L"sound"},
                      {L"display settings", L"display"},
                      {L"voice access", L"access"},
                      {L"browser", L"browser"},
                      {L"my browser", L"browser"},
                      {L"chrome", L"chrome"},
                      {L"google chrome", L"chrome"},
                      {L"edge", L"edge"},
                      {L"microsoft edge", L"edge"},
                      {L"firefox", L"firefox"},
                      {L"microsoft word", L"word"},
                      {L"word", L"word"},
                      {L"excel", L"excel"},
                      {L"power point", L"powerpoint"},
                      {L"powerpoint", L"powerpoint"},
                      {L"outlook", L"outlook"},
                      {L"teams", L"teams"},
                      {L"spotify", L"spotify"},
                      {L"discord", L"discord"},
                      {L"steam", L"steam"},
                      {L"fusion", L"autodesk fusion"},
                      {L"fusion three sixty", L"autodesk fusion"},
                      {L"fusion 360", L"autodesk fusion"},
                      {L"google", L"google"},
                      {L"you tube", L"youtube"},
                      {L"youtube", L"youtube"},
                      {L"gmail", L"gmail"},
                      {L"g mail", L"gmail"},
                      {L"google drive", L"drive"},
                      {L"wikipedia", L"wikipedia"},
                      {L"chat g p t", L"chatgpt"},
                      {L"chatgpt", L"chatgpt"}};
    return a;
}
struct Step {
    S op, arg;
    int n;
    Step(S o = L"", S a = L"", int i = 0) : op(std::move(o)), arg(std::move(a)), n(i) {}
    explicit operator bool() const { return !op.empty(); }
};
inline bool is(const S &s, const S &list) {
    return !s.empty() && !has(s, L" ") && has(L" " + list + L" ", L" " + s + L" ");
}
inline bool dangerousApp(S s) {
    s = compact(s);
    for (auto w :
         {L"powershell", L"terminal", L"cmd",        L"commandprompt", L"registryeditor", L"regedit",
          L"wscript",    L"cscript",  L"mshta",      L"bash",          L"conhost",        L"pwsh",
          L"rundll",     L"python",   L"uninstall",  L"remov",         L"install",        L"diskpart",
          L"shutdown",   L"script",   L"formatdisk", L"runas",         L"setup",          L"resetthispc",
          L"credential", L"password", L"taskmgr",    L"windowstools"})
        if (has(s, w))
            return true;
    return s.empty() || s == L"run" || s == L"wsl";
}
inline bool legalApp(const S &s) {
    if (s.empty() || s.size() > 56 || dangerousApp(s))
        return false;
    for (auto c : s)
        if (!(iswalnum(c) || c == ' ' || c == '-' || c == '+'))
            return false;
    return true;
}
inline bool inputRisk(const S &op) {
    return is(op, L"click right double drag close closetab paste undo redo save enter space bksp type "
                  L"find bold italic underline launch open search switchto refresh newtab restoretab");
}
inline bool needsTarget(const S &op) {
    return !is(
        op,
        L"open launch search stop cancel confirm help compact hide grid monitor highlight louder "
        L"quieter mute media nextsong prevsong switch switchto desktop taskview notifications start");
}
inline Step parseOne(const S &raw) {
    S s = norm(raw);
    if (s.empty() || s.size() > 420)
        return {};
    auto it = fixed().find(s);
    if (it != fixed().end())
        return {it->second};
    for (auto p : {L"open ", L"launch ", L"start ", L"go to "}) {
        if (!starts(s, p))
            continue;
        S a = s.substr(wcslen(p));
        auto f = apps().find(a);
        if (f != apps().end())
            return {L"open", f->second};
        if (legalApp(a))
            return {L"launch", a};
        return {};
    }
    for (const auto &pair : Words{{L"switch to ", L"switchto"},
                                  {L"search for ", L"search"},
                                  {L"search the web for ", L"search"},
                                  {L"google ", L"search"},
                                  {L"look up ", L"search"},
                                  {L"find ", L"find"},
                                  {L"type ", L"type"},
                                  {L"write ", L"type"},
                                  {L"dictate ", L"type"},
                                  {L"help me ", L"ai"},
                                  {L"guide me ", L"ai"},
                                  {L"ask ", L"ai"}})
        if (starts(s, pair.first)) {
            S a = s.substr(pair.first.size());
            if (pair.second == L"type") {
                auto pos = raw.find_first_not_of(L" \t");
                if (pos != S::npos)
                    pos = raw.find_first_of(L" \t", pos);
                if (pos != S::npos)
                    pos = raw.find_first_not_of(L" \t", pos);
                if (pos != S::npos)
                    a = raw.substr(pos);
            }
            return {pair.second, a};
        }
    for (auto &pair : Words{{L"click ", L"click"},
                            {L"right click ", L"right"},
                            {L"double click ", L"double"},
                            {L"move to ", L"move"},
                            {L"point to ", L"point"},
                            {L"highlight ", L"point"},
                            {L"zoom ", L"zoom"},
                            {L"zoom into ", L"zoom"}}) {
        if (!starts(s, pair.first))
            continue;
        S a = s.substr(pair.first.size());
        for (auto p : {L"on ", L"number ", L"cell ", L"into "})
            if (starts(a, p))
                a = a.substr(wcslen(p));
        int n = number(a);
        if (n)
            return {pair.second, L"", n};
        if (pair.second == L"zoom" || a.empty() || iswdigit(a.front()))
            return {};
        return {pair.second, a};
    }
    return {};
}
struct Plan {
    vector<Step> steps;
    S problem;
    bool ignored = false;
    explicit operator bool() const { return !steps.empty() && problem.empty() && !ignored; }
};
inline bool chainAllowed(const Step &a) {
    return is(a.op, L"open max min restore left snapright grid numbers help compact up down scrollleft "
                    L"scrollright pagedown pageup top bottom louder quieter mute media nextsong "
                    L"prevsong newtab nexttab prevtab zoomin zoomout zoomreset");
}
inline Plan parse(S phrase, bool speech = false, bool direct = false) {
    Plan out;
    for (auto c : phrase)
        if (c < 32 || c == 127) {
            out.problem = L"Use one line per command.";
            return out;
        }
    if (phrase.size() > 480) {
        out.problem = L"Shorten the command.";
        return out;
    }
    S s = norm(phrase);
    if (starts(s, L"computer ")) {
        s = s.substr(9);
        phrase = s;
    } else if (speech && !direct && s != L"stop listening" && s != L"cancel" && s != L"microphone off") {
        out.ignored = true;
        return out;
    }
    if (starts(s, L"please ")) {
        s = s.substr(7);
        phrase = s;
    }
    if (speech && has(s, L"[unk]")) {
        out.problem = L"Unclear audio. Please repeat.";
        return out;
    }
    if (starts(s, L"type ") || starts(s, L"write ") || starts(s, L"dictate ") ||
        starts(s, L"help me ") || starts(s, L"guide me ") || starts(s, L"ask ") ||
        starts(s, L"search for ")) {
        Step a = parseOne(phrase);
        if (a)
            out.steps.push_back(a);
        else
            out.problem = L"Shorten the phrase.";
        return out;
    }
    if (speech && s.find(L" then ") == S::npos) {
        auto join = s.find(L" and ");
        if (join != S::npos && chainAllowed(parseOne(s.substr(0, join))) &&
            chainAllowed(parseOne(s.substr(join + 5))))
            s.replace(join, 5, L" then ");
    }
    for (;;) {
        auto p = s.find(L" then ");
        S x = s.substr(0, p);
        if (p != S::npos && x.size() > 4 && x.substr(x.size() - 4) == L" and")
            x.resize(x.size() - 4);
        Step a = parseOne(x);
        if (!a) {
            out.problem = L"Try “show grid” or “show commands”.";
            return out;
        }
        if ((p != S::npos || !out.steps.empty()) && !chainAllowed(a)) {
            out.problem = L"Say that command separately.";
            return out;
        }
        if (out.steps.size() >= 6) {
            out.problem = L"Use up to six steps.";
            return out;
        }
        out.steps.push_back(a);
        if (p == S::npos)
            break;
        s = s.substr(p + 6);
    }
    return out;
}
struct Box {
    int x = 0, y = 0, w = 0, h = 0;
    int cx() const { return x + w / 2; }
    int cy() const { return y + h / 2; }
    bool contains(int a, int b) const { return a >= x && a < x + w && b >= y && b < y + h; }
};
inline Box cell(Box b, int n) {
    if (n < 1 || n > 9 || b.w < 3 || b.h < 3)
        return {};
    int x = (n - 1) % 3, y = (n - 1) / 3;
    return {b.x + b.w * x / 3, b.y + b.h * y / 3, b.w * (x + 1) / 3 - b.w * x / 3,
            b.h * (y + 1) / 3 - b.h * y / 3};
}
struct Item {
    S name;
    Box box;
    int role = 0;
};
inline int matchLabel(const vector<Item> &items, const S &label) {
    S q = compact(label);
    if (q.empty())
        return -1;
    int exact = -1, part = -1;
    for (int i = 0; i < (int)items.size(); ++i) {
        S n = compact(items[i].name);
        if (n == q)
            exact = (exact == -1 ? i : -2);
        else if (q.size() > 2 && has(n, q))
            part = (part == -1 ? i : -2);
    }
    return exact != -1 ? exact : part;
}
inline S urlQuote(const string &utf8) {
    constexpr wchar_t hex[] = L"0123456789ABCDEF";
    S out;
    for (unsigned char c : utf8) {
        if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' ||
            c == '_' || c == '.' || c == '~')
            out += wchar_t(c);
        else {
            out += L'%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}
inline string ascii(const S &s) {
    string b;
    for (wchar_t c : s)
        b += c < 128 ? char(c) : '?';
    return b;
}
inline S widen(const string &s) { return S(s.begin(), s.end()); }
inline string grammar() {
    std::set<string> list = {"[unk]",
                             "computer",
                             "computer please",
                             "and then",
                             "then",
                             "stop listening",
                             "cancel",
                             "computer type",
                             "computer search for",
                             "computer find",
                             "computer write",
                             "computer dictate",
                             "computer highlight",
                             "computer switch to",
                             "computer click",
                             "computer point to",
                             "computer help me",
                             "computer guide me",
                             "computer ask",
                             "computer open",
                             "computer launch"};
    auto add = [&](const S &s) {
        list.insert(ascii(s));
        list.insert("computer " + ascii(s));
    };
    for (auto &e : fixed())
        if (e.first != L"press backspace")
            add(e.first);
    for (auto &e : apps()) {
        if (e.first == L"chatgpt" || e.first.find_first_of(L"0123456789") != S::npos)
            continue;
        add(L"open " + e.first);
        add(L"switch to " + e.first);
    }
    for (int i = 1; i <= 99; i++) {
        for (auto p : {L"click ", L"move to ", L"right click ", L"double click ", L"point to "})
            add(p + words(i));
        if (i <= 9)
            add(L"zoom " + words(i));
    }
    for (auto s : {"please", "computer click number", "zoom into", "computer search the web for",
                   "computer look up", "computer google", "computer start", "computer go to",
                   "computer show me", "open", "write", "type", "help me", "ask", "find", "search for",
                   "switch to", "guide me", "point to"})
        list.insert(s);
    return J(list).dump();
}
// Model output is data only. Even a syntactically valid suggestion must be reviewed.
struct Suggestion {
    string op;
    int target = 0;
    string hint;
};
inline Suggestion suggestion(const string &src, size_t count) {
    if (src.size() > 3000)
        return {};
    J j = J::parse(src, nullptr, false);
    if (!j.is_object() || j.size() != 3 || !j.contains("action") || !j["action"].is_string() ||
        !j.contains("target") || !j["target"].is_number_integer() || !j.contains("hint") ||
        !j["hint"].is_string())
        return {};
    string op = j["action"].get<string>(), hint = j["hint"].get<string>();
    if (!is(widen(op), L"point click down up tab back done unsure") || hint.empty() || hint.size() > 240)
        return {};
    for (unsigned char c : hint)
        if (c < 32 || c == 127)
            return {};
    if (j["target"] < 0 || j["target"] > 99)
        return {};
    int n = j["target"].get<int>();
    if ((op == "point" || op == "click") ? (n < 1 || n > (int)count) : (n != 0))
        return {};
    return {op, n, hint};
}
