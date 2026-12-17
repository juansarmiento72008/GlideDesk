#include "voice.hpp"
#include <iostream>
#include <fstream>
int main(int argc, char **argv) {
    Voice v;
    if (!v.init()) {
        std::cerr << "Speech engine initialization failed\n";
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        std::ifstream in(argv[i], std::ios::binary);
        short b[320];
        v.reset();
        int n = 0, last = 0, got = 0;
        while (in.read((char *)b, sizeof b)) {
            n += 20;
            float energy = 0;
            for (short x : b)
                energy += float(x) * x;
            if (energy > 320.f * 220 * 220)
                last = n;
            auto t = nowMs();
            auto heard = v.feed(b, 320, false);
            if (!heard.phrase.empty()) {
                got++;
                auto plan = parse(heard.phrase, true);
                S op = L"REJECT";
                if (plan && !heard.rejected) {
                    auto a = plan.steps.front();
                    op = a.op;
                    if (a.n)
                        op += L":" + to_wstring(a.n);
                    if (!a.arg.empty())
                        op += L":" + a.arg;
                }
                std::cout << argv[i] << " | " << ascii(heard.phrase) << " | " << ascii(op) << " | "
                          << heard.confidence << " | " << n - last << " | " << nowMs() - t << std::endl;
            }
        }
        if (!got)
            std::cout << argv[i] << " | - | IGNORED" << std::endl;
    }
}
