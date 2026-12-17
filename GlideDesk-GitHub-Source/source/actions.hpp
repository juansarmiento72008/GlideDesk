#pragma once
#include "panel.hpp"
inline HWND active() {
    HWND h = GetForegroundWindow();
    if (h == a.panel || h == a.glass || !h)
        return nullptr;
    return h;
}
inline bool sameBox(Box v, Box w) { return v.x == w.x && v.y == w.y && v.h == w.h && v.w == w.w; }
inline void unreview() {
    if (a.reviewing()) {
        a.review = {};
        a.resize();
    }
}
inline void drop(bool hide = true) {
    ++bus().job;
    a.busy = false;
    a.next = 0;
    a.queue.clear();
    a.waitUntil = 0;
    a.waitFor = nullptr;
    a.expectApp.clear();
    a.aiBudget = 0;
    a.aiGoal.clear();
    unreview();
    if (hide)
        a.clearLayer();
}
inline void fail(S text, S hint = L"Please try again.") {
    drop();
    a.message(std::move(text), std::move(hint));
}
inline void endType() {
    if (!a.typing)
        return;
    a.typing = false;
    ShowWindow(a.entry, SW_HIDE);
    SetWindowTextW(a.entry, L"");
    if (GetForegroundWindow() == a.panel && IsWindow(a.prev))
        SetForegroundWindow(a.prev);
    a.resize();
}
inline void stopMic(S title = L"Microphone off", S hint = L"Session stopped. No commands queued.") {
    auto &b = bus();
    b.mic = false;
    ++b.serial;
    SetEvent(b.change);
    drop();
    endType();
    a.mark = false;
    a.ready = false;
    a.practice = false;
    a.last.clear();
    a.partial.clear();
    a.latency = -1;
    a.message(std::move(title), std::move(hint));
}
inline void beginMic(bool practice) {
    stopMic();
    if (!practice && !a.hasStop) {
        a.message(L"Emergency stop unavailable", L"Close conflicting apps and restart GlideDesk.");
        return;
    }
    a.practice = practice;
    a.idle = nowMs();
    auto &b = bus();
    ++b.serial;
    b.mic = true;
    SetEvent(b.change);
    a.message(L"Starting microphone…", L"Using the Windows default input device.");
}
inline void toggleVoice() {
    if (bus().mic)
        stopMic();
    else
        beginMic(false);
}
inline void showGrid(bool next = false) {
    if (next)
        a.screen = following(a.screen ? a.screen : MonitorFromPoint(cursor(), MONITOR_DEFAULTTONEAREST));
    else
        a.screen = MonitorFromPoint(cursor(), MONITOR_DEFAULTTONEAREST);
    a.overlay(GRID, display(a.screen), active(), 30000);
    a.message(L"Grid ready", L"Try “computer zoom five” to get closer.");
}
inline void askReview(Step action, S description, HWND target, POINT pos = {}, POINT end = {},
                      bool ai = false) {
    a.queue.clear();
    a.next = 0;
    a.review = {action,
                description,
                target,
                target ? focusOf(target) : nullptr,
                pos,
                end,
                nowMs() + 12000,
                target ? titleOf(target) : S(),
                ai,
                target ? bounds(target) : Box{}};
    a.resize();
    a.message(ai ? L"Review the AI suggestion" : L"Check before I act",
              target ? shorten(titleOf(target), 54) : L"Review this request.");
}
inline void scan(Step action) {
    HWND h = active();
    if (!h || restricted(h)) {
        fail(L"Select a regular app first.", L"Protected windows are unavailable.");
        return;
    }
    if (action.op == L"ai" && !bus().smart) {
        fail(L"Local AI guidance is off", L"Turn it on under Options after setting up Ollama.");
        return;
    }
    a.clearLayer();
    a.scanTarget = h;
    a.scanStep = action;
    a.scanEnds = nowMs() + (action.op == L"ai" ? 36000 : 4000);
    a.busy = true;
    unsigned n = ++bus().job;
    if (!startScan(h, n, action.op == L"ai" ? action.arg : S())) {
        fail(L"Still waiting for the previous scan.", L"Try “show grid” for immediate control.");
        return;
    }
    a.message(action.op == L"ai" ? L"Checking with your local model…" : L"Finding controls…",
              L"Say “cancel” to stop.");
}
inline void targetPoint(const Step &action, Box box, S label, bool ai = false) {
    POINT p{box.cx(), box.cy()};
    HWND h = active();
    a.clearLayer();
    HWND at = rootAt(p);
    if (!at || at == a.panel || at == a.glass) {
        fail(L"Move the Glide Desk panel", L"Drag its top edge away from the target.");
        return;
    }
    if (action.op == L"point") {
        a.overlay(RING, box, h, 3400);
        a.message(shorten(label, 43), L"Highlighted on your screen.");
        return;
    }
    if (action.op == L"move") {
        if (!SetCursorPos(p.x, p.y)) {
            fail(L"Could not move pointer.");
            return;
        }
        a.overlay(RING, {int(p.x) - 12, int(p.y) - 12, 24, 24}, h, 1000);
        a.message(L"Pointer moved", shorten(label, 60));
        return;
    }
    if (!h || at != h || restricted(h)) {
        fail(L"Select that window first.", L"The pointer must be inside the active app.");
        return;
    }
    Box circle{int(p.x) - 12, int(p.y) - 12, 24, 24};
    a.overlay(RING, circle, h, 12500);
    S op = action.op == L"double" ? L"Double click" : action.op == L"right" ? L"Right click" : L"Click";
    askReview(action, op + L"  ·  " + shorten(label, 60), h, p, {}, ai);
}
inline void targetItem(const Step &step, int i, bool ai = false) {
    if (i < 0 || i >= (int)a.items.size()) {
        fail(L"No such number", L"Say “show numbers” to try again.");
        return;
    }
    Item x = a.items[i];
    targetPoint(step, x.box, to_wstring(i + 1) + L"  " + x.name, ai);
}
inline void scanned(Event &e) {
    if (e.seq != bus().job || !a.busy)
        return;
    a.busy = false;
    if (!a.scanTarget || active() != a.scanTarget || restricted(active())) {
        fail(L"Window changed. Scan cancelled.");
        return;
    }
    a.items = std::move(e.list);
    if (e.what == SMART) {
        auto op = wide(e.suggestion.op);
        if (op.empty()) {
            fail(e.text, L"Use a direct command instead.");
            return;
        }
        if (op == L"done" || op == L"unsure") {
            a.message(shorten(e.text, 48),
                      op == L"done" ? L"Check the result on screen." : L"Try a more specific command.");
            a.aiBudget = 0;
            return;
        }
        if (op == L"point" || op == L"click") {
            targetItem({op}, e.suggestion.target - 1, true);
            if (op == L"point" && a.layer == RING)
                a.sub = shorten(e.text, 57);
        } else {
            static const Words names = {{L"tab", L"Press Tab"},
                                        {L"up", L"Scroll up"},
                                        {L"down", L"Scroll down"},
                                        {L"back", L"Go back"}};
            if (!names.count(op)) {
                fail(L"Unsupported suggestion.");
                return;
            }
            askReview({op}, names.at(op) + L"  ·  " + shorten(e.text, 50), active(), {}, {}, true);
        }
        return;
    }
    if (a.items.empty()) {
        showGrid();
        a.message(L"Using a grid instead", L"No accessible buttons. Say “zoom five”.");
        return;
    }
    if (a.scanStep.op != L"numbers") {
        int i = matchLabel(a.items, a.scanStep.arg);
        if (i >= 0) {
            targetItem(a.scanStep, i);
            return;
        }
        a.message(i == -2 ? L"More than one match" : L"Label not found",
                  L"Choose a number or say “show grid”.");
    } else
        a.message(to_wstring(a.items.size()) + L" controls found",
                  L"Say “computer point to five” or choose a number.");
    a.overlay(LABELS, {}, active(), 30000);
}
inline bool boundTo(const S &id, HWND h) {
    if (!h)
        return false;
    auto app = compact(fileOf(h)), title = compact(titleOf(h)), n = compact(id);
    if (is(id, L"downloads documents pictures explorer"))
        return app == L"explorerexe";
    if (is(id, L"microphone sound display access settings"))
        return app == L"systemsettingsexe" || has(title, L"settings");
    if (is(id, L"browser google youtube gmail drive wikipedia chatgpt"))
        return is(app, L"chromeexe msedgeexe firefoxexe braveexe operaexe");
    if (id == L"word")
        return app == L"winwordexe";
    if (id == L"powerpoint")
        return app == L"powerpntexe";
    return has(app, n) || has(title, n);
}
inline void scheduleNext(const Step &last, HWND before) {
    if (a.queue.empty()) {
        a.next = 0;
        return;
    }
    a.origin = active();
    a.next = nowMs() + 160;
    if (last.op == L"open") {
        a.expectApp = last.arg;
        a.waitFor = before;
        a.waitUntil = nowMs() + 4500;
    }
}
inline void act(Step step, bool approved = false, Review r = {}) {
    S o = step.op;
    HWND h = active();
    if (needsTarget(o) && (!h || restricted(h))) {
        fail(L"Select a regular app first.", L"Commands are blocked in protected windows.");
        return;
    }
    if (modified() && !is(o, L"grid help compact hide ai numbers monitor")) {
        fail(L"Release modifier keys and try again.");
        return;
    }
    if (o == L"help" || o == L"compact") {
        a.mini = o == L"compact";
        a.options = false;
        a.resize();
        a.message(a.mini ? L"Compact view" : L"Commands", L"Say “show commands” to expand.");
    } else if (o == L"grid" || o == L"monitor")
        showGrid(o == L"monitor");
    else if (o == L"hide") {
        a.clearLayer();
        a.message(L"Overlay hidden");
    } else if (o == L"zoom") {
        if (a.layer != GRID || step.n < 1 || step.n > 9) {
            fail(L"First say “show grid”.");
            return;
        }
        Box b = cell(a.region, step.n);
        if (b.w < 45 || b.h < 36) {
            a.message(L"Smallest grid reached", L"Say “move to five” or “click two”.");
            return;
        }
        a.overlay(GRID, b, h, 30000);
        a.message(L"Zoomed into " + to_wstring(step.n), L"Choose another number or say “click five”.");
    } else if (o == L"numbers") {
        scan(step);
        return;
    } else if (o == L"ai") {
        a.aiGoal = step.arg;
        a.aiBudget = 5;
        scan(step);
        return;
    } else if (o == L"highlight") {
        auto p = cursor();
        a.overlay(RING, {int(p.x) - 13, int(p.y) - 13, 26, 26}, h, 3000);
        a.message(L"Pointer highlighted");
    } else if (is(o, L"moveleft moveright moveup movedown")) {
        auto p = cursor();
        p.x += o == L"moveleft" ? -45 : o == L"moveright" ? 45 : 0;
        p.y += o == L"moveup" ? -45 : o == L"movedown" ? 45 : 0;
        if (!SetCursorPos(p.x, p.y)) {
            fail(L"Could not move pointer.");
            return;
        }
        a.message(L"Pointer moved");
    } else if (o == L"mark") {
        auto p = cursor();
        if (rootAt(p) != h) {
            fail(L"Point inside the active app.");
            return;
        }
        a.mark = true;
        a.anchor = p;
        a.markedWindow = h;
        a.message(L"Drag start marked", L"Move the pointer, then say “drag here”.");
    } else if (!approved && o == L"drag") {
        if (!a.mark || a.markedWindow != h || rootAt(a.anchor) != h || rootAt(cursor()) != h) {
            fail(L"First say “mark here” in this app.");
            return;
        }
        askReview(step, L"Drag from the marked point to the current pointer.", h, a.anchor, cursor());
        return;
    } else if (!approved && is(o, L"click double right point move")) {
        if (step.n) {
            if (a.layerTarget && (a.layerTarget != h || !sameBox(a.targetBox, bounds(h)))) {
                fail(L"Window changed. Please retarget.");
                return;
            }
            if (a.layer == GRID && step.n <= 9) {
                auto pos = cell(a.region, step.n);
                targetPoint(step, {pos.cx() - 10, pos.cy() - 10, 20, 20},
                            L"Grid cell " + to_wstring(step.n));
            } else if (a.layer == LABELS)
                targetItem(step, step.n - 1);
            else
                fail(L"Say “show numbers” or “show grid”.");
        } else if (!step.arg.empty())
            scan(step);
        else {
            auto p = cursor();
            targetPoint(step, {int(p.x) - 12, int(p.y) - 12, 24, 24}, L"Current pointer position");
        }
        return;
    } else if (!approved && (inputRisk(o) || is(o, L"search open switchto"))) {
        S caption;
        if (o == L"launch" && resolve(step, a.links).empty()) {
            fail(L"That shortcut is unavailable.", L"Use “open start menu” or a listed app.");
            return;
        }
        if (o == L"type" || o == L"find" || o == L"search" || o == L"launch") {
            if (step.arg.size() > 75) {
                fail(L"Please use a shorter phrase.", L"Limit each request to 75 characters.");
                return;
            }
            caption = (o == L"type"     ? L"Type  ·  "
                       : o == L"find"   ? L"Find  ·  "
                       : o == L"search" ? L"Search Google  ·  "
                                        : L"Launch  ·  ") +
                      step.arg;
        } else
            caption = shorten(a.last, 74);
        askReview(step, caption, needsTarget(o) ? h : nullptr);
        return;
    } else if (is(o, L"open launch search")) {
        auto path = resolve(step, a.links);
        if (path.empty() || !launchFile(path)) {
            fail(L"Could not open " + shorten(step.arg, 32), L"Check whether the app is installed.");
            return;
        }
        a.message(o == L"search" ? L"Opening search" : L"Opening " + shorten(step.arg, 36),
                  L"Request sent to Windows.");
    } else if (o == L"switchto") {
        if (!switchTo(step.arg, a.panel)) {
            fail(L"No unique window found.", L"Try “switch windows”.");
            return;
        }
        a.message(L"Window selected");
    } else {
        if (o != L"drag" && !is(o, L"click right double"))
            a.clearLayer();
        bool ok = false;
        if (is(o, L"click double right drag")) {
            if (!approved || rootAt(r.point) != h || (o == L"drag" && rootAt(r.destination) != h)) {
                fail(L"Target changed. Action cancelled.");
                return;
            }
            a.clearLayer();
            ok = mouseAct(o, r.point, r.destination);
            a.mark = false;
        } else if (o == L"max" || o == L"min" || o == L"restore") {
            ok = ShowWindowAsync(h, o == L"max"   ? SW_MAXIMIZE
                                    : o == L"min" ? SW_MINIMIZE
                                                  : SW_RESTORE) != FALSE;
        } else if (o == L"type")
            ok = typeText(step.arg);
        else if (o == L"find") {
            ok = chord({VK_CONTROL, 'F'});
            if (ok) {
                a.queue.clear();
                a.origin = h;
                a.queue.push_back({L"findtext", step.arg});
                a.next = nowMs() + 240;
                a.message(L"Finding text…");
                return;
            }
        } else if (o == L"findtext")
            ok = typeText(step.arg);
        else if (is(o, L"up down scrollleft scrollright")) {
            if (rootAt(cursor()) != h) {
                fail(L"Move the pointer over the active app.", L"Use “show grid” and “move to five”.");
                return;
            }
            bool vertical = o == L"up" || o == L"down";
            vector<INPUT> d{mouse(vertical ? MOUSEEVENTF_WHEEL : MOUSEEVENTF_HWHEEL,
                                  (o == L"up" || o == L"scrollright" ? 1 : -1) * 3 * WHEEL_DELTA)};
            ok = input(d);
        } else if (shortcuts().count(o))
            ok = chord(shortcuts().at(o));
        if (!ok) {
            fail(L"Windows did not accept that action.", L"Select a regular app and try again.");
            return;
        }
        a.message(o == L"type"       ? L"Text entered"
                  : o == L"findtext" ? L"Find text entered"
                                     : shorten(a.last, 48),
                  L"Command sent.");
    }
    scheduleNext(step, h);
}
inline void approve() {
    if (!a.reviewing()) {
        a.message(L"No action awaiting confirmation.");
        return;
    }
    auto r = a.review;
    unreview();
    if (nowMs() > r.until ||
        (r.window && (r.window != active() || focusOf(r.window) != r.focus ||
                      titleOf(r.window) != r.targetTitle || !sameBox(r.rect, bounds(r.window))))) {
        fail(L"Target changed or confirmation expired.", L"Please repeat the original command.");
        return;
    }
    a.last = r.description;
    act(r.step, true, r);
    if (r.ai && a.aiBudget > 0 && --a.aiBudget > 0 && bus().smart && active() == r.window &&
        !a.aiGoal.empty()) {
        a.origin = r.window;
        a.queue.push_back({L"observe", a.aiGoal});
        a.next = nowMs() + 750;
    }
}
inline void dispatch(const S &text, bool spoken, bool rejected = false, long long audioEnd = 0) {
    auto plan = parse(text, spoken, bus().direct);
    if (plan.ignored && spoken)
        return;
    a.idle = nowMs();
    a.partial.clear();
    if (spoken && audioEnd && a.idle >= audioEnd && a.idle - audioEnd < 10000)
        a.latency = int(a.idle - audioEnd);
    else
        a.latency = -1;
    if (rejected || !plan) {
        drop();
        a.message(rejected ? L"Please repeat that" : plan.problem, shorten(text, 55));
        return;
    }
    S op = plan.steps.front().op;
    if (op == L"stop") {
        stopMic();
        return;
    }
    if (op == L"cancel") {
        a.mark = false;
        drop();
        a.message(L"Cancelled", L"No actions queued.");
        return;
    }
    if (a.practice) {
        a.message(shorten(text, 49), L"Practice only. Nothing was executed.");
        return;
    }
    if (op == L"confirm") {
        if (a.reviewing()) {
            a.message(L"Physical confirmation required", L"Click Confirm on the panel or say cancel.");
        } else {
            a.message(L"No action awaiting confirmation.");
        }
        return;
    }
    drop(false);
    a.last = shorten(text, 90);
    if (a.layer == RING)
        a.clearLayer();
    a.queue = std::deque<Step>(plan.steps.begin() + 1, plan.steps.end());
    act(plan.steps.front());
}
inline void tick() {
    auto &b = bus();
    auto t = nowMs();
    if (b.mic && t - a.idle > 600000) {
        stopMic(L"Stopped after 10 minutes of inactivity.");
        return;
    }
    if (b.mic) {
        int level = b.meter;
        if (abs(a.level - level) > 5 || (level == 0 && a.level != 0)) {
            a.level = level;
            a.invalidate();
        }
    }
    if (a.reviewing() && t > a.review.until) {
        fail(L"Confirmation expired.", L"No action taken.");
        return;
    }
    if (a.busy && t > a.scanEnds) {
        fail(L"The app took too long.", L"Use “show grid” instead.");
        return;
    }
    if (a.layer != CLEAR &&
        ((a.ends && t > a.ends) ||
         (a.layerTarget && !a.typing &&
          (active() != a.layerTarget || !sameBox(a.targetBox, bounds(a.layerTarget)))))) {
        a.clearLayer();
        if (a.reviewing())
            fail(L"Target changed. Action cancelled.");
    }
    if (a.next && t >= a.next && !a.queue.empty() && !a.reviewing()) {
        HWND h = active();
        if (!a.expectApp.empty()) {
            if (!boundTo(a.expectApp, h)) {
                if (t > a.waitUntil)
                    fail(L"App did not become active in time.", L"Remaining steps cancelled.");
                return;
            }
            a.origin = h;
            a.expectApp.clear();
            a.waitFor = nullptr;
        }
        if (a.origin != h) {
            fail(L"Window changed. Remaining steps cancelled.");
            return;
        }
        auto task = a.queue.front();
        a.queue.pop_front();
        a.next = 0;
        if (task.op == L"observe")
            scan({L"ai", task.arg});
        else
            act(task);
    }
}
