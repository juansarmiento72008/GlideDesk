# Glide Desk 1.0 preview

A native Win32 application written in C++17. Use the bundled binary on Windows 11 x64. No terminal or developer tools are required to use the program. The source is included for inspection and modification.

## Rebuild the Windows GUI

The distributed preview was cross-compiled on Linux with Zig 0.13.0 and the Windows GNU target. Run the following from the source directory with Zig 0.13.0 on PATH. Keep the output executable beside the speech directory. This command uses the supplied resources and vendored JSON headers.

```shell
zig rc glide.rc glide.res
zig c++ -target x86_64-windows-gnu -std=c++17 -fno-exceptions -O2 -municode -Wl,--subsystem,windows -fno-sanitize=undefined -DNDEBUG -Wall -I. -Ivendor main.cpp glide.res -o ../GlideDesk.exe -luser32 -lkernel32 -lshell32 -lole32 -loleaut32 -lgdi32 -lgdiplus -lwinhttp -ldwmapi -luuid -ladvapi32 -lcomctl32 -lwinmm -lwtsapi32 -s
```

## Test the shared code on Linux

From the extracted GlideDesk directory, use a C++17 compiler. The first test has no external runtime dependencies. The second test requires the Linux version of Vosk 0.3.45 in the dynamic library search path and 16 kHz mono signed 16-bit little-endian PCM samples without headers. It never sends mouse or keyboard input.

```shell
g++ -std=c++17 -O2 -Isource/vendor source/test.cpp -o test
./test
g++ -std=c++17 -O2 -Isource/vendor source/voice_test.cpp -ldl -o voice-test
./voice-test samples/*.pcm
```

The included speech-results.tsv reports the synthetic checks. Each phrase was synthesized with eSpeak NG using the listed voices and rates, resampled from 22050 Hz to 16000 Hz, padded with 0.2 seconds of silence before and 1.5 seconds after speech, and fed in 20 ms frames. Results can vary slightly across builds. The 18 short commands per voice include grid selection, window actions, keyboard input, microphone control and app opening. The eight other phrases per voice check for accidental activation. A recognized open request for an unknown name still requires an installed, eligible shortcut and confirmation before the application can launch it.

The optional local model uses WinHTTP and the Ollama tags and chat endpoints on IPv4 loopback. Only a bounded JSON action vocabulary is accepted. No local model is bundled. Do not assume the loopback server is private if you configured it to proxy requests elsewhere.

## Source map

- main.cpp creates the panel, handles mode changes, hotkeys and shutdown.
- panel.hpp draws the panel, review UI, grid and numbered controls.
- core.hpp parses commands, checks allowed sequences, selects labels, and validates local model responses.
- voice.hpp implements the streaming decoder and confidence checks.
- workers.hpp manages WinMM audio and asynchronous scans and model requests.
- windows.hpp handles Windows accessibility, input events, window lookup and app launching.
- actions.hpp checks the active target and confirmation before dispatching actions.

## Windows validation still needed

Test on a standard account with a non-sensitive window. Check microphone permission, Practice, stop shortcut, open Calculator, overlay visibility, point to a button, cancellation, changed-window cancellation, and a confirmed click. Test a short phrase in an empty Notepad document. Check different DPI settings, keyboard layouts and displays. If installed, test the optional local model with a blank app. Do not test against sensitive data.
