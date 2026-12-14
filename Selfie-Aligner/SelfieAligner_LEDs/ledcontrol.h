#pragma once

// Include std headers
#include <array>
#include <memory>
#include <vector>

// Include framework headers
#include <action.h>
#include <configurablegpio.h>
#include <configurableint64.h>

// Include local headers
#include "pcf8574_led.hpp"
#include "riolines.h"

// Include Qt headers
#include <QObject>
#include <QTimer>

/**
 * @brief PCF8574N LED control through the two rio optocoupler outputs
 *
 * Controls the Red (P7), X (P6) and O (P5) LED channels of the Selfie Aligner. SCL is camera pin 7 / OUT 1,
 * SDA is camera pin 8 / OUT 2. The bus is write-only: the ACK is clocked but cannot be read, so every state
 * shown to the user is the REQUESTED state, never a measured one.
 *
 * The I2C protocol itself lives in the SDK-independent class led::Pcf8574Leds (pcf8574_led.hpp), the rio
 * specifics (polarity, release, delay) in RioLines (riolines.h). This class provides the Cockpit actions,
 * the tests, the safe shutdown and the logging.
 */
class LedControl : public QObject {
    // This Qt macro is needed for the signal/slot mechanism
    Q_OBJECT

public:
    /**
     * @brief Constructor
     * @param parent optional parent object
     *
     * Creates all actions and configurables and requests all LEDs off once the event loop runs.
     */
    explicit LedControl(QObject* parent = nullptr);

    /**
     * @brief Destructor
     *
     * Requests all LEDs off and releases both bus lines.
     */
    ~LedControl() override;

    /**
     * @brief Safe shutdown
     *
     * Stops running tests, requests all LEDs off, releases both bus lines and disables the controls.
     * Call this when the app terminates.
     */
    void shutdown();

private:
    /**
     * @brief One bus line (SCL or SDA) and its Cockpit pin assignment
     */
    struct BusLine {
        BusLine(const QByteArray& id, const QString& name, int connectorPin, int hardwareOutput);

        QString name;
        int pin;
        int output;
        IDS::NXT::ConfigurableGPIO gpio;
        QString previousAssignment;
    };

    /**
     * @brief One LED channel (a PCF8574N port bit) and its ON / OFF actions
     */
    struct LedChannel {
        LedChannel(const QByteArray& id, const QString& name, int portBit);

        quint8 mask() const {
            return static_cast<quint8>(1u << bit);
        }

        QString name;
        int bit;
        IDS::NXT::Action on;
        IDS::NXT::Action off;
        bool requestedOn = false;
    };

    /**
     * @brief One step of a timed LED test: which channels are requested ON
     */
    struct TestStep {
        quint8 onMask;
        QString label;
    };

    /**
     * @brief The PCB mapping agreed with electronics (PCF8574N port bit numbers)
     */
    enum { RedBit = 7, XBit = 6, OBit = 5 };

    // Declaration order matters: the bus lines must exist before RioLines, RioLines before the driver.
    std::unique_ptr<BusLine> _scl;
    std::unique_ptr<BusLine> _sda;
    RioLines _lines;
    led::Pcf8574Leds _driver;
    std::array<std::unique_ptr<LedChannel>, 3> _leds;

    IDS::NXT::Action _allOff;
    IDS::NXT::Action _startWalkingTest;
    IDS::NXT::Action _startFullTest;
    IDS::NXT::Action _stopWalkingTest;
    IDS::NXT::Action _status;
    IDS::NXT::ConfigurableInt64 _address;
    IDS::NXT::ConfigurableInt64 _halfPeriodUs;
    QTimer _testTimer;

    /**
     * @brief Requested state as ON-mask: bit n set = LED on port Pn requested ON
     *
     * The active-low inversion to the wire byte lives only in led::Pcf8574Leds.
     */
    quint8 _requestedMask = 0;
    quint8 _activeAddress = 0x20;
    std::vector<TestStep> _testSteps;
    QString _testName;
    int _testStep = -1;
    bool _writing = false;
    bool _stopping = false;

    bool busReady() const;
    bool testRunning() const;
    bool writeMaskAtAddress(quint8 onMask, quint8 address, const QString& reason, bool warnIfUnavailable = true);
    bool writeMask(quint8 onMask, const QString& reason, bool warnIfUnavailable = true);

    void setLed(LedChannel& led, bool on);
    void setRequestedMask(quint8 onMask);
    void allOff(bool writeToDevice = true, bool report = true);
    void startTest(const QString& name, std::vector<TestStep> steps, int intervalMs);
    void advanceTest();
    void stopTest(bool writeOff = true, bool report = true);
    void addressChanged(qint64 address);
    void assignmentChanged(BusLine& line, const QString& pin);
    void refreshControls();
    void reportStatus();
    void log(const QString& text, bool warning = false);
};
