# Selfie Aligner - LED intensity from an ini file

Software part of the Selfie Aligner PoE project (Experts in Teams 2026, 4TECH Robotics).

Requirement from the project description:
"Pulse width modulation for adjusting the light intensity must be variable and set from values in an ini-file."

The program reads `selfie_light.ini` and makes a PWM signal on the two camera
outputs that switch the LEDs (Opto OUT 1 and Opto OUT 2 of the IDS NXT rio).

## Files

```
src/      ini reading and software PWM (no camera code, builds on any PC)
app/      PC demo: runs the PWM on simulated outputs and measures the duty cycle
tests/    unit tests
config/   example selfie_light.ini
nxt/      IDS NXT vision app that runs the same code on the camera
```

## Build and run on a PC

```bash
cmake -S . -B build
cmake --build build
./build/selfie_light_tests
./build/selfie_light_demo config/selfie_light.ini 2
```

## ini file

```ini
[pwm]
frequency_hz = 1000       ; 100 - 2000
max_duty_percent = 80     ; thermal limit, no output goes above this

[output1]                 ; Opto OUT 1
intensity_percent = 60    ; 0 - 100

[output2]                 ; Opto OUT 2
intensity_percent = 60    ; 0 - 100
```

- A setting that is missing keeps its default value.
- If the file has an error (not a number, out of range, unknown setting) the
  whole file is rejected and the camera keeps the settings it had before.
  The errors are written to the vision app log with the line number.

## How the PWM works

The camera outputs can only be switched on and off, so the PWM is made in
software in its own thread. At the start of every period both outputs are
switched on, and each one is switched off again after its on-time
(`period * duty / 100`). A new config is used from the next period.

## Camera app (nxt/)

Built with IDS NXT Vision App Creator, same structure as the IDS "Basic" example.
The app reads the ini file at start, and again when "Reload light config" is
pressed in IDS NXT cockpit.

Still to do before it runs on the camera:
1. `NxtDigitalOutput::set()` - the IDS NXT API call that switches the output.
2. Copy an `avatar.png` into `nxt/` and set `NXT_SDK` in `SelfieLight.pro`.
3. Check where the ini file ends up on the camera (the app expects it next to the binary).
4. Measure the real outputs with an oscilloscope.

## Open questions

- Which PWM frequency does the PCB/LED side need?
- How are the 3 LED groups connected to the 2 outputs?
- Can the camera switch the outputs fast enough for software PWM? If not,
  a microcontroller on the PCB should make the PWM, and the camera only sends
  the intensity. The ini reading is needed in both cases.
