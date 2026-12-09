### Debugging Heap Corruption

To catch heap corruption, buffer overruns, or use-after-free crashes in Visual Studio, enable Full Page Heap on your executable using gflags.exe.
Page Heap places an inaccessible guard page right after every heap allocation. The exact moment your code reads or writes out of bounds—or touches freed memory—Windows triggers an immediate access violation, 
breaking directly on the offending line in Visual Studio.

> gflags /p /enable YourApp.exe /full

Windows Global Flags Editor (gflags.exe) with Visual Studio
----------------------------------------------------------------

* What it does: Toggles low-level Windows diagnostics like Page Heap (catching heap corruption, buffer overruns, and leaks) and Show loader snaps (DLL loading diagnostics in Visual Studio's Output window).
* Where to find it: Included in Debugging Tools for Windows (via the Windows SDK), typically at C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\gflags.exe (or x86 / arm64).
* Using it with Visual Studio: Set flags on your specific target executable (gflags /i YourApp.exe +sls or via the Image File tab in the UI) rather than system-wide so Visual Studio's debugger surfaces per-app diagnostics cleanly. Run as Administrator.

Full Page Heap uses significantly more RAM and slows down allocations. Once you fix the bug, turn it off:

> gflags /p /disable YourApp.exe

Debugging a Memory Leak
----------------------------

If your app isn't crashing from corruption, enable the User Mode Stack Trace Database (+ust) so you can capture allocation call stacks with UMDH (umdh.exe):
1. Enable stack tracing: gflags /i YourApp.exe +ust
2. Capture snapshots: Run umdh -p:<PID> -f:snap1.txt before and umdh -p:<PID> -f:snap2.txt after the leak occurs.
3. Compare snapshots: Run umdh -d snap1.txt snap2.txt > diff.txt to see which call stacks grew.
4. Disable when done: gflags /i YourApp.exe -ust

### Implementing Game Loop

This is a demonstration of a basic game loop implementation in win32 & SDL. VSYNC should be enabled (possibly with OpenGL) to match display refresh rate. Sleep is not recommended as it is unreliable.

Source is the famous Glenn Fiedler article on Gaffer on Games website.

[Gaffer on Games - Fix your timestep!](https://gafferongames.com/post/fix_your_timestep/)

In the early days of the project, handmade.cpp was directly included in win32_handmade.cpp via #include "handmade.cpp"

However, as the architecture evolved to support live code editing (hot-reloading), this structure changed


Phase 1: The Unity Build (Early Days)

Initially, Casey compiled the entire project as a single translation unit (a "Unity Build"). To achieve this, the platform layer textually pasted the game code right into itself:
• win32_handmade.cpp explicitly used #include "handmade.cpp".
• The compiler handled it as one giant file, allowing quick compilation without a complex build system.

Phase 2: DLL Separation for Hot-Reloading (Later Days)

When live loop editing and hot-reloading were introduced, win32_handmade.cpp could no longer directly include handmade.cpp. They had to be split into two separate compilation units so the game could be compiled into a separate dynamic library (handmade.dll):
• win32_handmade.cpp: Compiles into win32_handmade.exe. It dropped the direct inclusion of handmade.cpp. Instead, it includes handmade_platform.h to understand the shared structs and function pointers needed to communicate with the game.
• handmade.cpp: Compiles independently into handmade.dll. The Win32 platform layer unloads and reloads this DLL at runtime whenever it detects a fresh build
