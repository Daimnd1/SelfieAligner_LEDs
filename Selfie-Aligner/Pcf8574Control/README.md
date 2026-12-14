# Selfie PCF8574 Control 0.2.0

IDS NXT rio VApp that controls three LED groups through a TI PCF8574N I/O
expander using two optocoupler outputs as a write-only, bit-banged I2C master.

This version merges two earlier code bases:

* the **deployable VApp** (Cockpit actions, safe shutdown, pin-assignment
  handling, Logbook reporting), and
* the **clean portable driver** (`pcf8574_led.hpp`) that is unit-tested on a PC.

## Files

| File | Purpose | Needs SDK? |
|---|---|---|
| `pcf8574_led.hpp` | Portable core: START/STOP, address + data bytes, ACK clocks, active-low LED mask handling, address validation. The **only** place that knows the protocol. | No |
| `riolines.h` | Rio glue: adapts two `ConfigurableGPIO` outputs to the core's `I2cLines` (polarity, release, delay). | Yes |
| `pcf8574control.h/.cpp` | The VApp: Cockpit actions, tests, safety OFF, assignment/address handling, logging. | Yes |
| `main.cpp`, `manifest.json`, `Pcf8574Control.pro`, ... | Unchanged packaging files. | Yes |
| `host_test.cpp` | PC-only simulated bus: decodes frames, checks datasheet timing minimums. | No |

## Agreed mapping

| Source | Destination | Role |
|---|---|---|
| rio M12 pin 7 / Opto OUT 1 | PCF8574N SCL | Serial clock |
| rio M12 pin 8 / Opto OUT 2 | PCF8574N SDA | Serial data |
| rio M12 pin 6 / Opto OUT COM | PCB reference | Output common |
| PCF8574N P7 | Red LEDs | Active-low |
| PCF8574N P6 | X LEDs (corners) | Active-low |
| PCF8574N P5 | O LEDs (white ring) | Active-low |

Default 7-bit address `0x20` (A2=A1=A0=GND); configurable 32..39 in Cockpit.
P0..P4 are unused and kept high.

## Behaviour

* Red / X / O ON and OFF, ALL OFF, status report to the Logbook.
* **Walking test**: Red -> X -> O, one second each, then all OFF.
* **Full bring-up test** (from the portable version): singles, then Red+X,
  Red+O, X+O, then all three, 1.5 s each, then all OFF. Run it only after the
  single-channel test passed and the PCF8574N current budget is confirmed.
  Both tests are non-blocking (QTimer); the event loop keeps running.
* Every user action writes a full transaction (never skipped by a cache): the
  write is blind, so a safety OFF must not trust "already sent".
* Startup, normal termination, address change and bus-assignment change request
  all LEDs OFF (`0xFF`) and release both lines.
* Default half-period 1000 us (about 500 Hz nominal). The portable core's own
  default is 10 us (about 50 kHz) for standalone use; the app overrides it from
  the Cockpit setting before every write.

## Verification status

Verified on a PC (`host_test.cpp`, simulated bus, 160 checks):

* frame = START, address byte, data byte, STOP, 18 clocked bits
* `0x40` for address `0x20`; `0x4E` for `0x27`; `0x4A` for `0x25`
* app bytes: Red `0x7F`, X `0xBF`, O `0xDF`, all off `0xFF`, plus all pair/all-on combinations
* SDA released during both ACK slots; both lines idle-high after each write
* SCL high >= 4 us, low >= 4.7 us, bus-free >= 4.7 us
* invalid addresses are refused with **no** bus traffic; `allOff()` always sends

Run: `g++ -std=c++11 -Wall -Wextra -o host_test host_test.cpp && ./host_test`

**Not verified:** the real IDS NXT build (the VApp was only syntax-checked
against hand-written stand-ins for the documented API, not the real SDK) and
anything on hardware. Build with Vision App Creator (kit `NXT-3.1.0-aarch64`,
`NXT_SDK = 2.1.0`) or `qmake Pcf8574Control.pro && make -j2 && make nxtbundle`.

## Important limitation: blind writes

Both camera lines are outputs. The app releases SDA and clocks the ninth bit so
the PCF8574N can acknowledge, but it cannot read that ACK, so it cannot detect a
missing chip, wrong address, stuck line, arbitration loss or clock stretching.
Cockpit and Logbook show **requested** state, never measured state.

## Electronics requirements before connection

1. Use the rio outputs as open-collector switches with approved external
   pull-ups; they are not 5 V logic outputs or LED supplies.
2. Set both camera output polarities to normal / non-inverted.
   `ConfigurableGPIO::set(true)` = conduct = line LOW; `set(false)` = release.
   (This is the single polarity assumption, in `riolines.h`.) Prove it first with
   the direct `OutputControl` app.
3. Confirm PCF8574N VCC, A2/A1/A0, GND, pull-up value, LED resistors/current and
   the connection of Opto OUT COM.
4. TI limits are not a PCB budget: 25 mA per low port, 100 mA total VCC/GND, weak
   high-state drive. Use MOSFET/LED driver stages where needed.
5. Do not rely on software shutdown after a crash, forced stop or loss of camera
   power; verify the PCB's power-up and fault behaviour.

In Cockpit assign SCL to physical OUT 1 and SDA to physical OUT 2 (never call
`setAssignedPin()` from code; the SDK stores assignments in permanent memory).
Leave pin 12 / exposure flash outside this app. Stop other apps driving OUT 1/2.
Never power the rio via PoE and external camera power simultaneously.

## Bench acceptance sequence

1. PCF disconnected: with `OutputControl` and a scope prove pin 7/8 mapping,
   normal polarity, released-high behaviour, safe idle.
2. Connect the approved breadboard/PCB; check SCL/SDA levels and idle-high.
3. Press ALL OFF; decode: START, `0x40`, ACK clock, `0xFF`, ACK clock, STOP, and
   observe whether the PCF pulls SDA low in both ACK slots.
4. Run the walking test; expect `0x7F`, `0xBF`, `0xDF`, `0xFF`.
5. Check TI input timing at the PCF pins: rise <= 1 us, fall <= 0.3 us, no extra
   SCL edges, >= 4 us high / 4.7 us low.
6. Repeat 100+ writes; test app restart, normal stop and camera reboot. Record
   firmware, app versions, pull-ups, voltages, decoded bytes, scope captures and
   actual LED response.
7. Only then run the full bring-up test.

If nothing lights: pin assignment, I2C address, Vcc, pull-ups, wiring, then polarity.
Do not change the pattern during an exposure. No PWM/brightness control, and do
not integrate with exposure timing until the above passes.
