# Selfie Aligner | Virtual lighting bench

## Demonstration

**Offline:** Extract the project, then open Selfie-Aligner.html at the top of the extracted folder. The entire demo is embedded in that file. Run the steps below using the sliders for V1.

**Live C++:** On Windows, put Python 3.12 and MSYS2 UCRT64 g++ on PATH. Double-click Start.cmd to compile and launch. Keep the console open while presenting. The local server binds only to the loopback interface and opens the system browser. Close the console to stop it. No IDS software or camera is needed.

After changing the simulator or controller, rebuild and run `python run.py --export` here to refresh the top-level HTML before running verify.py. For a standalone presentation open Selfie-Aligner.html directly. This replays eight C++ frame traces and previews PWM targets in JavaScript. INI editing and Windows measurements require Start.cmd. Restart Start.cmd after source changes.

1. Select Red ring to reproduce the illuminated prototype. Drag to orbit, scroll to zoom, or press Front. Save PNG exports the model view.
2. Remove cover to expose the corner group. Run Walking test, then Full bring-up test. Both finish off. Use All off to interrupt. Explode separates the housing, electronics, camera and lighting assembly.
3. Select All on, then Wrong address, then All off. The requested byte becomes 0xFF while the virtual receiver retains 0x1F. Reconnect to resend. This fault assumes the chip remains powered.
4. Switch to V1 and run the sample INI. Set OUT 1 to 95% and OUT 2 to 30%. The 80% ceiling limits OUT 1. The plot shows the target. Windows timing is sampled separately for 300 ms per update.

## Reproduction

Run these commands in PowerShell from this directory. The V1 build uses CMake and Ninja with the same compiler.

    .\build.cmd
    python run.py --export
    python verify.py
    g++ -std=c++14 -I../Selfie-Aligner/SelfieAligner_LEDs ../Selfie-Aligner/SelfieAligner_LEDs/tests/host_test.cpp -o host_test.exe
    .\host_test.exe
    cmake -S ../V1 -B ../V1/build -G Ninja
    cmake --build ../V1/build
    ..\V1\build\selfie_light_tests.exe
    ..\V1\build\selfie_light_demo.exe ../V1/config/selfie_light.ini 1

The bridge uses [V1 sources](../V1/src/) and the [V2 driver](../Selfie-Aligner/SelfieAligner_LEDs/pcf8574_led.hpp). It excludes both camera adapters. The verification script checks eight bus frames, capped PWM targets, partial reload and invalid INI rejection. The V1 test executable also checks wall-clock timing. See the [measurement notes](Report-notes.md) for known Windows failures.

![Exploded assembly](screenshots/V2-Assembly.png)

![Full bring-up sequence](screenshots/V2-Bringup.png)

![Latched outputs after a wrong-address write](screenshots/V2-Fault.png)

## V1 slow motion

Run the sample INI and set red to 95%, white to 30% and the duty limit to 80%. Select Slow motion. At 1,000 Hz a 1 ms target cycle takes one second to play. Both groups turn on together. White turns off after 0.3 seconds and red after 0.8 seconds. Pause or drag the time slider to inspect the two outputs. Try 500 Hz to double the cycle time. Exit slow motion to restore average brightness. The graph always spans 10 ms of target time. Playback uses calculated targets, independent of the Windows timing sample.

![Desktop PWM measurements](screenshots/V1-PWM.png)
