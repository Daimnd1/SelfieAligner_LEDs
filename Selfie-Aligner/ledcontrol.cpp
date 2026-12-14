// Include the own header
#include "ledcontrol.h"

// Include framework headers
#include <hardwarepin.h>
#include <signaler.h>

// Include Qt headers
#include <QCoreApplication>
#include <QLoggingCategory>
#include <QStringList>
#include <utility>

// to enable/disable specific log messages edit qtlogging.ini
static QLoggingCategory lc{"myvapp.ledcontrol"};

LedControl::BusLine::BusLine(const QByteArray& id, const QString& lineName, int connectorPin, int hardwareOutput)
    : name{lineName}
    , pin{connectorPin}
    , output{hardwareOutput}
    , gpio{id + "_output", IDS::NXT::ConfigurableGPIO::Type::Output} {
    previousAssignment = gpio.assignedPin();
    gpio.setTitle(QString("%1 - assign camera pin %2 / OUT %3").arg(name).arg(pin).arg(output));
    gpio.setDescription(QString("Required mapping: camera pin %1 / Opto OUT %2 -> PCF8574N %3. "
                                "Use normal, non-inverted output polarity. The external PCB must provide "
                                "the pull-up and approved open-collector wiring.")
                            .arg(pin)
                            .arg(output)
                            .arg(name));
}

LedControl::LedChannel::LedChannel(const QByteArray& id, const QString& channelName, int portBit)
    : name{channelName}
    , bit{portBit}
    , on{id + "_on", false}
    , off{id + "_off", false} {
    on.setTitle(QString("%1 ON (PCF P%2)").arg(name).arg(bit));
    off.setTitle(QString("%1 OFF (PCF P%2)").arg(name).arg(bit));
    on.setDescription("Send a complete PCF8574N write transaction. The PCB uses active-low LED outputs.");
    off.setDescription("Send a complete PCF8574N write transaction with this LED channel off.");
}

LedControl::LedControl(QObject* parent)
    : QObject{parent}
    , _scl{new BusLine("scl", "SCL", 7, 1)}
    , _sda{new BusLine("sda", "SDA", 8, 2)}
    , _lines{_scl->gpio, _sda->gpio}
    , _driver{_lines}
    , _allOff{"all_leds_off"}
    , _startWalkingTest{"start_walking_test"}
    , _startFullTest{"start_full_test"}
    , _stopWalkingTest{"stop_walking_test"}
    , _status{"report_pcf8574_status"}
    , _address{"pcf8574_address_7bit", 0x20}
    , _halfPeriodUs{"bus_half_period_us", 1000} {
    _leds[0].reset(new LedChannel("red_led", "Red LED", RedBit));
    _leds[1].reset(new LedChannel("x_led", "X LED", XBit));
    _leds[2].reset(new LedChannel("o_led", "O LED", OBit));

    _allOff.setTitle("ALL LEDS OFF");
    _allOff.setDescription("Write 0xFF so P7, P6 and P5 are high/off, then release SDA and SCL.");
    _allOff.setZIndex(0);
    _startWalkingTest.setTitle("Run Red -> X -> O test (1 second each)");
    _startWalkingTest.setDescription("One-shot wiring test. Exactly one known LED channel is requested ON at a "
                                     "time; the test finishes with all channels OFF.");
    _startWalkingTest.setZIndex(1);
    _startFullTest.setTitle("Run full bring-up test (singles, pairs, all; 1.5 s each)");
    _startFullTest.setDescription("One-shot bring-up test: Red, X, O, then Red+X, Red+O, X+O, then all three, then "
                                  "all OFF. WARNING: the pair and all-on steps switch several LED groups at once. "
                                  "Run it only after the single-channel test passed and the total PCF8574N "
                                  "current (100 mA max) is confirmed.");
    _startFullTest.setZIndex(2);
    _stopWalkingTest.setTitle("Stop test and turn all LEDs OFF");
    _stopWalkingTest.setZIndex(3);
    _status.setTitle("Write PCF8574N status to Logbook");
    _status.setZIndex(4);

    _address.setTitle("PCF8574N 7-bit address (decimal)");
    _address.setDescription("32 means 0x20 and requires A2=A1=A0=GND. Valid PCF8574 addresses are decimal 32-39 "
                            "(0x20-0x27). This is not the 8-bit write byte.");
    _address.setRange(::led::Pcf8574Leds::AddressMin, ::led::Pcf8574Leds::AddressMax);
    _address.setZIndex(0);
    _halfPeriodUs.setTitle("Bus half-period (microseconds)");
    _halfPeriodUs.setDescription("Delay between bit-banged bus edges. Default 1000 us gives a deliberately slow "
                                 "nominal clock near 500 Hz. Linux may stretch it; that is acceptable because the "
                                 "PCF8574 specifies no minimum SCL frequency. Edge rise/fall time must still be "
                                 "checked electrically.");
    _halfPeriodUs.setRange(100, 100000);
    _halfPeriodUs.setZIndex(1);

    _scl->gpio.setZIndex(10);
    _sda->gpio.setZIndex(11);
    for (size_t i = 0; i < _leds.size(); ++i) {
        LedChannel* led = _leds[i].get();
        led->on.setZIndex(20 + i * 2);
        led->off.setZIndex(21 + i * 2);
        connect(&led->on, &IDS::NXT::Action::executionDemanded, this, [this, led] { setLed(*led, true); });
        connect(&led->off, &IDS::NXT::Action::executionDemanded, this, [this, led] { setLed(*led, false); });
    }

    connect(&_scl->gpio, &IDS::NXT::ConfigurableGPIO::changedAssignment, this,
            [this](const QString& pin) { assignmentChanged(*_scl, pin); });
    connect(&_sda->gpio, &IDS::NXT::ConfigurableGPIO::changedAssignment, this,
            [this](const QString& pin) { assignmentChanged(*_sda, pin); });
    connect(&_allOff, &IDS::NXT::Action::executionDemanded, this, [this] { allOff(); });
    connect(&_startWalkingTest, &IDS::NXT::Action::executionDemanded, this, [this] {
        // One channel at a time: Red (P7), X (P6), O (P5).
        startTest("walking test", {{_leds[0]->mask(), "Red"}, {_leds[1]->mask(), "X"}, {_leds[2]->mask(), "O"}}, 1000);
    });
    connect(&_startFullTest, &IDS::NXT::Action::executionDemanded, this, [this] {
        const quint8 r = _leds[0]->mask();
        const quint8 x = _leds[1]->mask();
        const quint8 o = _leds[2]->mask();
        startTest("full bring-up test",
                  {{r, "Red"},
                   {x, "X"},
                   {o, "O"},
                   {static_cast<quint8>(r | x), "Red+X"},
                   {static_cast<quint8>(r | o), "Red+O"},
                   {static_cast<quint8>(x | o), "X+O"},
                   {static_cast<quint8>(r | x | o), "Red+X+O"}},
                  1500);
    });
    connect(&_stopWalkingTest, &IDS::NXT::Action::executionDemanded, this, [this] { stopTest(); });
    connect(&_status, &IDS::NXT::Action::executionDemanded, this, &LedControl::reportStatus);
    connect(&_address, &IDS::NXT::ConfigurableInt64::changed, this, &LedControl::addressChanged);
    connect(&_testTimer, &QTimer::timeout, this, &LedControl::advanceTest);
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, [this] { allOff(true, false); });

    _testTimer.setInterval(1000);
    _activeAddress = static_cast<quint8>(static_cast<qint64>(_address));
    _lines.release();
    refreshControls();

    // Configurable GPIO assignments are restored by the framework. Wait until
    // the event loop is ready before attempting the first deterministic OFF.
    QTimer::singleShot(0, this, [this] {
        allOff(true, false);
        reportStatus();
    });
}

LedControl::~LedControl() {
    shutdown();
}

void LedControl::shutdown() {
    _stopping = true;
    _testTimer.stop();
    allOff(true, false);
    _lines.release();
}

bool LedControl::busReady() const {
    return _lines.ready();
}

bool LedControl::testRunning() const {
    return _testStep >= 0 || _testTimer.isActive();
}

bool LedControl::writeMaskAtAddress(quint8 onMask, quint8 address, const QString& reason, bool warnIfUnavailable) {
    if (_writing) {
        if (warnIfUnavailable) {
            log("PCF8574N write refused: another transaction is active.", true);
        }
        return false;
    }
    if (!busReady()) {
        _lines.release();
        if (warnIfUnavailable) {
            log("PCF8574N write refused: assign unique SCL and SDA camera outputs first.", true);
        }
        refreshControls();
        return false;
    }
    if (!_driver.setAddress(address)) {
        if (warnIfUnavailable) {
            log("PCF8574N write refused: 7-bit address must be 0x20-0x27.", true);
        }
        return false;
    }
    _driver.setHalfPeriodUs(static_cast<unsigned>(static_cast<qint64>(_halfPeriodUs)));

    // Always force: the write is blind, so a cached "already sent" belief must
    // never suppress a transaction (especially an OFF).
    _writing = true;
    const bool sent = _driver.setPattern(onMask, true);
    _lines.release();
    _writing = false;
    if (!sent) {
        return false;
    }

    qCDebug(lc) << "blind write: address" << static_cast<int>(address) << "wire byte"
                << static_cast<int>(_driver.wire()) << "reason" << reason;
    log(QString("PCF8574N blind write requested: address 0x%1, byte 0x%2 (%3). "
                "ACK was clocked but cannot be observed by the camera outputs.")
            .arg(address, 2, 16, QLatin1Char('0'))
            .arg(_driver.wire(), 2, 16, QLatin1Char('0'))
            .arg(reason));
    refreshControls();
    return true;
}

bool LedControl::writeMask(quint8 onMask, const QString& reason, bool warnIfUnavailable) {
    return writeMaskAtAddress(onMask, _activeAddress, reason, warnIfUnavailable);
}

void LedControl::setRequestedMask(quint8 onMask) {
    _requestedMask = onMask;
    for (const auto& led : _leds) {
        led->requestedOn = (_requestedMask & led->mask()) != 0;
    }
}

void LedControl::setLed(LedChannel& led, bool on) {
    if (_stopping) {
        return;
    }
    stopTest(false, false);

    const quint8 next =
        on ? static_cast<quint8>(_requestedMask | led.mask()) : static_cast<quint8>(_requestedMask & ~led.mask());

    if (writeMask(next, QString("%1 %2").arg(led.name).arg(on ? "ON" : "OFF"))) {
        setRequestedMask(next);
    }
    refreshControls();
}

void LedControl::allOff(bool writeToDevice, bool report) {
    _testTimer.stop();
    _testStep = -1;
    bool wrote = false;
    if (writeToDevice && busReady()) {
        wrote = writeMask(0x00, "ALL OFF", false);
    }
    setRequestedMask(0x00);
    _lines.release();
    if (report) {
        log(wrote ? "All PCF8574N ports requested HIGH; Red, X and O LEDs requested OFF."
                  : "LED state reset to OFF in the app, but no verified device write occurred. Check bus "
                    "assignments and hardware state.",
            !wrote);
    }
    refreshControls();
}

void LedControl::startTest(const QString& name, std::vector<TestStep> steps, int intervalMs) {
    if (_stopping || !busReady()) {
        log(QString("%1 refused: assign unique SCL and SDA camera outputs first.").arg(name), true);
        refreshControls();
        return;
    }
    _testTimer.stop();
    _testName = name;
    _testSteps = std::move(steps);
    _testTimer.setInterval(intervalMs);
    _testStep = 0;
    advanceTest();
    if (_testStep >= 0) {
        _testTimer.start();
    }
    refreshControls();
}

void LedControl::advanceTest() {
    if (_testStep < 0) {
        return;
    }
    if (_testStep >= static_cast<int>(_testSteps.size())) {
        stopTest(true, false);
        log(QString("%1 completed; all LEDs requested OFF.").arg(_testName));
        return;
    }

    const TestStep& step = _testSteps[static_cast<size_t>(_testStep)];
    if (!writeMask(step.onMask, QString("%1: %2").arg(_testName).arg(step.label))) {
        stopTest(true, false); // best effort: try to turn everything off
        log(QString("%1 stopped because a bus write could not be issued.").arg(_testName), true);
        return;
    }
    setRequestedMask(step.onMask);
    ++_testStep;
    refreshControls();
}

void LedControl::stopTest(bool writeOff, bool report) {
    const bool wasRunning = testRunning();
    _testTimer.stop();
    _testStep = -1;
    if (writeOff) {
        allOff(true, report);
    } else {
        refreshControls();
    }
    if (report && wasRunning && !writeOff) {
        log("LED test stopped.");
    }
}

void LedControl::addressChanged(qint64 address) {
    if (!::led::Pcf8574Leds::isValidAddress(static_cast<unsigned>(address))) {
        return;
    }
    stopTest(false, false);

    const quint8 nextAddress = static_cast<quint8>(address);
    if (nextAddress == _activeAddress) {
        return;
    }

    // Best effort: turn off a device at the old address before switching.
    if (busReady()) {
        writeMaskAtAddress(0x00, _activeAddress, "OFF before address change", false);
    }
    _activeAddress = nextAddress;
    setRequestedMask(0x00);
    if (busReady()) {
        writeMask(0x00, "OFF after address change", false);
    }
    log(QString("PCF8574N 7-bit address changed to 0x%1. Confirm A2/A1/A0 wiring matches.")
            .arg(_activeAddress, 2, 16, QLatin1Char('0')));
    refreshControls();
}

void LedControl::assignmentChanged(BusLine& line, const QString& pin) {
    _testTimer.stop();
    _testStep = -1;
    if (!line.previousAssignment.isEmpty() && line.previousAssignment != pin) {
        IDS::NXT::Hardware::HardwarePin previous{line.previousAssignment};
        previous.setLevel(false); // release the previously assigned opto output
    }
    line.previousAssignment = pin;
    setRequestedMask(0x00);
    _driver.invalidate();
    _lines.release();
    if (busReady()) {
        writeMask(0x00, "OFF after bus assignment change", false);
    }
    log(QString("%1 assignment changed to [%2]. Required physical mapping is camera pin %3 / OUT %4. "
                "The app reset its requested state OFF; verify the PCB electrically before enabling LEDs.")
            .arg(line.name)
            .arg(pin)
            .arg(line.pin)
            .arg(line.output));
    refreshControls();
}

void LedControl::refreshControls() {
    const bool ready = !_stopping && busReady() && !_writing;
    const bool testing = testRunning();
    for (const auto& led : _leds) {
        led->on.setEnabled(ready && !testing);
        led->off.setEnabled(ready && !testing);
        led->on.setActive(led->requestedOn);
        led->off.setActive(!led->requestedOn);
    }
    _allOff.setEnabled(!_stopping && !_writing);
    _startWalkingTest.setEnabled(ready && !testing);
    _startFullTest.setEnabled(ready && !testing);
    _stopWalkingTest.setEnabled(!_stopping && testing);
}

void LedControl::reportStatus() {
    QStringList status;
    status << QString("SCL: camera pin 7 / OUT 1 -> %1")
                  .arg(_scl->gpio.isAssigned() ? _scl->gpio.assignedPin() : "UNASSIGNED");
    status << QString("SDA: camera pin 8 / OUT 2 -> %1")
                  .arg(_sda->gpio.isAssigned() ? _sda->gpio.assignedPin() : "UNASSIGNED");
    status << QString("Bus ready: %1; normal/non-inverted camera output polarity required")
                  .arg(busReady() ? "YES" : "NO");
    status << QString("PCF8574N 7-bit address: 0x%1; 8-bit write byte: 0x%2; half-period request: %3 us")
                  .arg(_activeAddress, 2, 16, QLatin1Char('0'))
                  .arg(static_cast<quint8>(_activeAddress << 1), 2, 16, QLatin1Char('0'))
                  .arg(static_cast<qint64>(_halfPeriodUs));
    status << QString("Requested port byte: 0x%1 (active-low LEDs; ON-mask 0x%2)")
                  .arg(static_cast<quint8>(~_requestedMask), 2, 16, QLatin1Char('0'))
                  .arg(_requestedMask, 2, 16, QLatin1Char('0'));
    for (const auto& led : _leds) {
        status << QString("P%1 %2: requested %3").arg(led->bit).arg(led->name).arg(led->requestedOn ? "ON" : "OFF");
    }
    status << "This transmitter clocks but cannot read ACK, detect a missing PCF8574N, arbitration, or a stuck bus. "
              "Requested state is not measured state.";
    status << "Scope acceptance: verify SDA/SCL low/high levels, <=1 us rise time, <=0.3 us fall time, correct "
              "START/address/data/ACK clocks/STOP, and no extra clock edges.";
    log(status.join("\n"));
}

void LedControl::log(const QString& text, bool warning) {
    IDS::NXT::Signaler::getInstance().postSignal(
        "SelfieAligner LEDs", warning ? IDS::NXT::Signaler::Severity::Warning : IDS::NXT::Signaler::Severity::Info,
        "PCF8574 control", text);
}
