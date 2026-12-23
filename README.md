# Selfie Aligner LED controllers

Explore the IDS NXT rio lighting assembly in a browser. Switch between two PWM outputs and three independently switched LED groups, inspect the waveforms, or disconnect the virtual receiver to see why a transmitted OFF command can leave LEDs lit.

![V2 red ring and bus trace](simulation/screenshots/V2-Prototype.png)

## Open the simulation without installing anything

Download the ZIP from the **feature/pwm-virtual-bench** branch and extract it first. Open **Selfie-Aligner.html** in a current desktop browser. It runs locally without internet, a camera, the IDS SDK or developer tools. See [START HERE.txt](START%20HERE.txt) for a two-minute walkthrough.

The offline page replays eight recorded V2 C++ traces and calculates V1 targets in JavaScript. It assumes active-low LED control. Confirm the board polarity before using the driver on hardware. For editable INI files and fresh timing measurements use the live version below.

## Run the live C++ bench on Windows

Install Python 3.12 and MSYS2 UCRT64 GCC. With both `python` and `g++` on PATH, run the following from the repository root in PowerShell.

    .\simulation\Start.cmd

The launcher builds the C++ bridge locally and opens a loopback web server. Close the console to stop it. See the [walkthrough and tests](simulation/README.md) for offline export and fault injection.

| Component | Source and scope |
| --- | --- |
| [V1 direct PWM](V1/README.md) | Two channels with INI reload and a duty ceiling. The camera GPIO adapter is unfinished. |
| [V2 PCF8574N](Selfie-Aligner/SelfieAligner_LEDs/README.md) | Existing camera project and portable active-low bus driver. Use the nested project directory. |
| [3D simulation](simulation/) | Compiles V1 sources and includes the V2 header directly. Uses simulated outputs and bus lines. |

![V1 slow motion PWM targets](simulation/screenshots/V1-Slow.png)

## Validation

The [test report](simulation/Report-notes.md) covers the model assumptions and measured limitations. Windows scheduling caused large deviations in observed duty in desktop tests, including two failing V1 timing assertions. Treat the slow-motion plot as a target. Verify actual timing and shutdown on hardware before relying on either controller. The simulator does not run the IDS SDK, model sensor images or estimate pose.
