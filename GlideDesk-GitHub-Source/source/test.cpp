// Portable deterministic unit tests. No microphone, internet or desktop access.
#include "core.hpp"
#include <iostream>
int main() {
    int passed = 0;
    auto check = [&](bool success, int line) {
        if (!success) {
            std::cerr << "Failure at line " << line << "\n";
            std::exit(1);
        }
        ++passed;
    };
#define CHECK(x) check(bool(x), __LINE__)
    CHECK(parse(L"Open Calculator").steps.at(0).arg == L"calculator");
    CHECK(parse(L"Computer please OPEN CALCULATOR", true).steps.at(0).arg == L"calculator");
    CHECK(parse(L"computer     open  notepad", true).steps.at(0).arg == L"notepad");
    CHECK(parse(L"open calculator", true).ignored);
    CHECK(parse(L"confirm", true).ignored);
    CHECK(parse(L"stop listening", true).steps.at(0).op == L"stop");
    CHECK(parse(L"cancel", true).steps.at(0).op == L"cancel");
    CHECK(parse(L"computer confirm", true).steps.at(0).op == L"confirm");
    CHECK(parse(L"scroll down", true, true));
    CHECK(!parse(L"computer click [unk] three", true));
    CHECK(!parse(L"computer open C:\\windows\\system32\\cmd.exe", true));
    for (auto s : {L"open powershell",
                   L"open cmd",
                   L"open explorer.exe",
                   L"open command prompt",
                   L"open cmd /c exit",
                   L"open shell:apps",
                   L"open file:///test",
                   L"open http://example.org/",
                   L"open terminal",
                   L"open ../readme",
                   L"open setup",
                   L"run tree",
                   L"delete my files",
                   L"press win r",
                   L"type one\nenter",
                   L"click 0",
                   L"click 500",
                   L"zoom 42 billion",
                   L"stop then open notepad",
                   L"click five then press enter",
                   L"open calculator then type test",
                   L"open calculator then launch example app",
                   L"open calculator then click five",
                   L"confirm then close tab",
                   L"open calculator then close window",
                   L"open calculator then stop listening",
                   L"zoom",
                   L"open ",
                   L"computer",
                   L""}) {
        auto p = parse(s);
        if (p)
            std::cerr << "Unexpected: " << ascii(s) << "\n";
        CHECK(!p);
    }
    CHECK(parse(L"type Try This Then Close").steps.at(0).arg == L"Try This Then Close");
    CHECK(parse(L"type Hello <<<command>>>").steps.at(0).arg == L"Hello <<<command>>>");
    CHECK(parse(L"computer type hello then click two", true).steps.size() == 1);
    CHECK(parse(L"computer open calculator then maximize window", true).steps.size() == 2);
    CHECK(parse(L"computer open calculator and maximize window", true).steps.size() == 2);
    CHECK(parse(L"open calculator and then maximize window").steps.size() == 2);
    CHECK(!parse(L"scroll down then scroll down then scroll down then scroll down then scroll down then "
                 L"scroll down then scroll down"));
    for (const auto &p : fixed()) {
        auto plan = parse(L"computer " + p.first, true);
        CHECK(plan && plan.steps.front().op == p.second);
    }
    for (const auto &p : apps()) {
        auto plan = parse(L"computer open " + p.first, true);
        CHECK(plan && plan.steps[0].op == L"open" && plan.steps[0].arg == p.second);
    }
    for (int n = 1; n <= 99; n++) {
        CHECK(number(words(n)) == n);
        CHECK(number(to_wstring(n)) == n);
        auto p = parse(L"computer click number " + words(n), true);
        CHECK(p && p.steps.at(0).n == n && p.steps.at(0).op == L"click");
    }
    CHECK(inputRisk(L"open"));
    CHECK(inputRisk(L"search"));
    CHECK(inputRisk(L"refresh"));
    CHECK(inputRisk(L"switchto"));
    CHECK(inputRisk(L"click"));
    CHECK(inputRisk(L"drag"));
    CHECK(inputRisk(L"paste"));
    CHECK(inputRisk(L"close"));
    CHECK(inputRisk(L"type"));
    CHECK(!inputRisk(L"grid"));
    CHECK(!inputRisk(L"numbers"));
    CHECK(!parse(S(500, L'x')));
    CHECK(!parse(L"type " + S(429, L'x')));
    CHECK(urlQuote("a b/++?&") == L"a%20b%2F%2B%2B%3F%26");
    CHECK(urlQuote("\xc3\xa1") == L"%C3%A1");
    for (auto b : vector<Box>{
             {-1920, 20, 1920, 1080}, {0, 0, 1366, 768}, {0, -1440, 2560, 1440}, {10, 20, 17, 43}}) {
        int area = 0;
        for (int n = 1; n <= 9; n++) {
            auto c = cell(b, n);
            CHECK(b.contains(c.cx(), c.cy()));
            CHECK(c.w > 0 && c.h > 0);
            area += c.w * c.h;
        }
        CHECK(area == b.w * b.h);
        CHECK(cell(b, 0).w == 0 && cell(b, 10).h == 0);
    }
    vector<Item> items = {
        {L"File", {}}, {L"New file", {}}, {L"New tab", {}}, {L"Settings", {}}, {L"Settings", {}}};
    CHECK(matchLabel(items, L"file") == 0);
    CHECK(matchLabel(items, L"NEW") == -2);
    CHECK(matchLabel(items, L"new tab") == 2);
    CHECK(matchLabel(items, L"Settings") == -2);
    CHECK(matchLabel(items, L"Update") == -1);
    CHECK(suggestion(R"({"action":"click","target":1,"hint":"Choose File"})", 1).op == "click");
    CHECK(suggestion(R"({"action":"up","target":0,"hint":"Look above"})", 0).op == "up");
    for (auto text : {R"({"action":"click","target":2,"hint":"test"})",
                      R"({"action":"point","target":0,"hint":"test"})",
                      R"({"action":"click","target":-1,"hint":"test"})",
                      R"({"action":"open","target":0,"hint":"test"})",
                      R"({"action":"type","target":0,"hint":"test"})",
                      R"({"action":"tab","target":1,"hint":"test"})",
                      R"({"action":"click","target":1,"hint":"test","code":"bad"})",
                      R"({"action":"click","target":"1","hint":"test"})",
                      R"({"action":"click","target":1,"hint":"bad\ntext"})",
                      R"({"action":"click","target":1,"hint":false})",
                      R"({"action":"click","target":999999999999999999999,"hint":"test"})",
                      R"({"action":"shell","target":0,"hint":"test"})", "not json", "null", "[]", "{}"})
        CHECK(suggestion(text, 1).op.empty());
    auto lex = J::parse(grammar(), nullptr, false);
    CHECK(lex.is_array() && lex.size() > 1000);
    std::cout << passed << " checks passed. Grammar contains " << lex.size() << " entries.\n";
}
