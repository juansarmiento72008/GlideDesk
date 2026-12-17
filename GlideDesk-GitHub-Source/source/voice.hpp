#pragma once
#include "core.hpp"
#ifndef _WIN32
#include <dlfcn.h>
#endif
// Shared 16 kHz streaming recognizer. The small grammar stays hot. Only open-ended
// requests are decoded a second time using the general English vocabulary.
struct Spoken {
    S phrase;
    float confidence = 0;
    bool rejected = false;
    int tail = 0;
};
struct Voice {
    void *lib = nullptr;
    void *model = nullptr;
    void *cmd = nullptr;
    void *freeform = nullptr;
    void (*vosk_set_log_level)(int) = nullptr;
    void *(*vosk_model_new)(const char *) = nullptr;
    void (*vosk_model_free)(void *) = nullptr;
    void *(*vosk_recognizer_new)(void *, float) = nullptr;
    void *(*vosk_recognizer_new_grm)(void *, float, const char *) = nullptr;
    void (*vosk_recognizer_free)(void *) = nullptr;
    void (*vosk_recognizer_set_words)(void *, int) = nullptr;
    int (*vosk_recognizer_accept_waveform_s)(void *, const short *, int) = nullptr;
    const char *(*vosk_recognizer_result)(void *) = nullptr;
    const char *(*vosk_recognizer_final_result)(void *) = nullptr;
    const char *(*vosk_recognizer_partial_result)(void *) = nullptr;
    void (*vosk_recognizer_reset)(void *) = nullptr;
    vector<short> phrase;
    S partial;
    int parts = 0, voiced = 0, quiet = 0;
    bool streaming = false;
    size_t replayed = 0;
    bool init(const char *modelpath = "speech/model") {
        if (cmd)
            return true;
#ifdef _WIN32
        wchar_t path[32768];
        DWORD n = GetFullPathNameW(L"speech\\libvosk.dll", 32768, path, nullptr);
        if (!n || n >= 32768)
            return false;
        lib = (void *)LoadLibraryExW(path, nullptr,
                                     LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
#define GV_PROC(x)                                                                                      \
    x = reinterpret_cast<decltype(x)>(GetProcAddress((HMODULE)lib, #x));                                \
    if (!x)                                                                                             \
    return false
#else
        lib = dlopen("libvosk.so", RTLD_NOW);
#define GV_PROC(x)                                                                                      \
    x = reinterpret_cast<decltype(x)>(dlsym(lib, #x));                                                  \
    if (!x)                                                                                             \
    return false
#endif
        if (!lib)
            return false;
        GV_PROC(vosk_set_log_level);
        GV_PROC(vosk_model_new);
        GV_PROC(vosk_model_free);
        GV_PROC(vosk_recognizer_new);
        GV_PROC(vosk_recognizer_new_grm);
        GV_PROC(vosk_recognizer_free);
        GV_PROC(vosk_recognizer_set_words);
        GV_PROC(vosk_recognizer_reset);
        GV_PROC(vosk_recognizer_accept_waveform_s);
        GV_PROC(vosk_recognizer_result);
        GV_PROC(vosk_recognizer_final_result);
        GV_PROC(vosk_recognizer_partial_result);
#undef GV_PROC
        vosk_set_log_level(-1);
        model = vosk_model_new(modelpath);
        if (!model)
            return false;
        auto phrases = grammar();
        cmd = vosk_recognizer_new_grm(model, 16000.f, phrases.c_str());
        if (!cmd)
            return false;
        vosk_recognizer_set_words(cmd, 1);
        phrase.reserve(16 * 16000);
        return true;
    }
    ~Voice() {
        if (freeform)
            vosk_recognizer_free(freeform);
        if (cmd)
            vosk_recognizer_free(cmd);
        if (model)
            vosk_model_free(model);
#ifdef _WIN32
        if (lib)
            FreeLibrary((HMODULE)lib);
#else
        if (lib)
            dlclose(lib);
#endif
    }
    void reset() {
        phrase.clear();
        partial.clear();
        parts = voiced = quiet = 0;
        streaming = false;
        replayed = 0;
        if (cmd)
            vosk_recognizer_reset(cmd);
    }
    static Spoken read(const char *val, bool isPartial = false) {
        Spoken s;
        if (!val)
            return s;
        J j = J::parse(val, nullptr, false);
        const char *k = isPartial ? "partial" : "text";
        if (!j.is_object() || !j.contains(k) || !j[k].is_string())
            return s;
        s.phrase = widen(j[k].get<string>());
        if (isPartial || s.phrase.empty())
            return s;
        if (j.contains("result") && j["result"].is_array() && !j["result"].empty()) {
            float total = 0, first = 1;
            int n = 0;
            for (auto &w : j["result"])
                if (w.contains("conf") && w["conf"].is_number()) {
                    float x = w["conf"].get<float>();
                    if (!n)
                        first = x;
                    total += x;
                    ++n;
                }
            if (n)
                s.confidence = std::min(first, total / n);
            auto &last = j["result"].back();
            if (last.contains("end") && last["end"].is_number())
                s.tail = int(last["end"].get<double>() * 1000);
        }
        return s;
    }
    // Pass one 20 ms frame. The caller owns the audio. No recordings are written.
    Spoken feed(const short *data, int count, bool direct) {
        if (!cmd || count <= 0)
            return {};
        phrase.insert(phrase.end(), data, data + count);
        int state = vosk_recognizer_accept_waveform_s(cmd, data, count);
        if (state < 0) {
            reset();
            return {L"", 0, true};
        }
        float power = 0;
        for (int i = 0; i < count; i++)
            power += float(data[i]) * data[i];
        if (power > count * 200.f * 200.f) {
            voiced += count;
            quiet = 0;
        } else
            quiet += count;
        bool force = false;
        if (++parts % 5 == 0 && state == 0) {
            partial = read(vosk_recognizer_partial_result(cmd), true).phrase;
            if (!streaming && (direct || starts(partial, L"computer "))) {
                for (auto prefix : {L"type", L"write", L"dictate", L"help me", L"guide me", L"ask",
                                    L"search", L"find", L"point to", L"highlight", L"[unk]"})
                    if (starts(partial, prefix) || starts(partial, S(L"computer ") + prefix))
                        streaming = true;
            }
        }
        if (streaming && phrase.size() > replayed) {
            if (!freeform) {
                freeform = vosk_recognizer_new(model, 16000.f);
                if (freeform)
                    vosk_recognizer_set_words(freeform, 1);
            }
            if (freeform) {
                if (!replayed)
                    vosk_recognizer_reset(freeform);
                vosk_recognizer_accept_waveform_s(freeform, phrase.data() + replayed,
                                                  (int)(phrase.size() - replayed));
                replayed = phrase.size();
            }
        }
        if (state == 0 && quiet >= 16 * 260 && voiced >= 16 * 200 && !partial.empty() && !streaming) {
            S k = partial;
            if (starts(k, L"computer "))
                k = k.substr(9);
            if (!has(k, L"[unk]") && !starts(k, L"help") && !starts(k, L"type") && !starts(k, L"find") &&
                !starts(k, L"write") && !starts(k, L"search") && !starts(k, L"ask") &&
                !starts(k, L"guide") && !starts(k, L"dictate") && k != L"computer")
                force = true;
        }
        if (state == 0 && !force) {
            if (phrase.size() > 16000 * 16) {
                // Preserve recent audio even after long silence without creating a command mid-sentence.
                if (partial.empty() && !streaming) {
                    phrase.erase(phrase.begin(), phrase.end() - 24000);
                    return {};
                }
                reset();
                return {L"", 0, true};
            }
            return {};
        }
        Spoken fast = read(force ? vosk_recognizer_final_result(cmd) : vosk_recognizer_result(cmd));
        partial.clear();
        S key = fast.phrase;
        bool awake = starts(key, L"computer ");
        if (awake)
            key = key.substr(9);
        if (starts(key, L"please "))
            key = key.substr(7);
        auto parsed = parse(fast.phrase, true, direct);
        bool general = !parsed || has(key, L"[unk]");
        if (parsed) {
            auto &a = parsed.steps.front();
            general |= is(a.op, L"type ai find search launch") ||
                       (is(a.op, L"click double right point move") && !a.arg.empty());
        }
        if (!key.empty() && general && (awake || direct) && phrase.size() <= 16000 * 16) {
            if (!freeform) {
                freeform = vosk_recognizer_new(model, 16000.f);
                if (freeform)
                    vosk_recognizer_set_words(freeform, 1);
            }
            if (freeform) {
                int rc = 0;
                if (!replayed) {
                    vosk_recognizer_reset(freeform);
                    rc = vosk_recognizer_accept_waveform_s(freeform, phrase.data(), (int)phrase.size());
                }
                if (rc >= 0) {
                    auto flex = read(vosk_recognizer_final_result(freeform));
                    auto p = parse(flex.phrase, true, direct);
                    if (p && !p.ignored && (direct || starts(flex.phrase, L"computer "))) {
                        if (is(p.steps[0].op, L"type find search launch switchto point click right "
                                              L"double move ai open") ||
                            (!parsed && flex.confidence >= .90f))
                            fast = flex;
                    }
                }
            }
        }
        phrase.clear();
        parts = voiced = quiet = 0;
        streaming = false;
        replayed = 0;
        if (fast.phrase.empty())
            return {};
        auto finalPlan = parse(fast.phrase, true, direct);
        if (finalPlan.ignored)
            return {};
        bool stop = finalPlan && is(finalPlan.steps[0].op, L"stop cancel");
        bool confirm = finalPlan && finalPlan.steps[0].op == L"confirm";
        bool numbered = finalPlan && finalPlan.steps[0].n != 0;
        float minimum = confirm ? .85f : numbered ? .82f : direct ? .78f : .70f;
        if (!stop && (!finalPlan || fast.confidence < minimum))
            fast.rejected = true;
        return fast;
    }
};
