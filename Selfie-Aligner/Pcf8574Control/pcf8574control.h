#pragma once

#include "pcf8574_led.hpp"
#include "riolines.h"

#include <action.h>
#include <configurablegpio.h>
#include <configurableint64.h>
#include <vapp.h>
#include <QTimer>
#include <array>
#include <memory>
#include <vector>

class Pcf8574Control : public IDS::NXT::VApp
{
    Q_OBJECT

public:
    Pcf8574Control(int &argc, char **argv);
    ~Pcf8574Control() override;

protected:
    void imageAvailable(std::shared_ptr<IDS::NXT::Hardware::Image>) override;
    void abortVision() override;
    void prepareTermination() override;

private:
    struct BusLine {
        BusLine(const QByteArray &id, const QString &name, int connectorPin,
                int hardwareOutput);

        QString name;
        int pin;
        int output;
        IDS::NXT::ConfigurableGPIO gpio;
        QString previousAssignment;
    };

    struct LedChannel {
        LedChannel(const QByteArray &id, const QString &name, int portBit);

        quint8 mask() const { return static_cast<quint8>(1u << bit); }

        QString name;
        int bit;
        IDS::NXT::Action on;
        IDS::NXT::Action off;
        bool requestedOn = false;
    };

    // One step of a timed LED test: which channels are requested ON.
    struct TestStep {
        quint8 onMask;
        QString label;
    };

    // The PCB mapping agreed with electronics (PCF8574N port bit numbers).
    // An enum, not static const int: no out-of-class definition needed.
    enum { RedBit = 7, XBit = 6, OBit = 5 };

    // Declaration order matters: the bus lines must exist before RioLines,
    // and RioLines before the driver that uses it.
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

    // Requested state as an ON-mask: bit n set = LED on port Pn requested ON.
    // The active-low inversion to the wire byte lives only in led::Pcf8574Leds.
    quint8 _requestedMask = 0;
    quint8 _activeAddress = 0x20;
    std::vector<TestStep> _testSteps;
    int _testStep = -1;
    bool _writing = false;
    bool _stopping = false;

    bool busReady() const;
    bool testRunning() const;
    bool writeMaskAtAddress(quint8 onMask, quint8 address, const QString &reason,
                            bool warnIfUnavailable = true);
    bool writeMask(quint8 onMask, const QString &reason,
                   bool warnIfUnavailable = true);

    void setLed(LedChannel &led, bool on);
    void setRequestedMask(quint8 onMask);
    void allOff(bool writeToDevice = true, bool report = true);
    void startTest(const QString &name, std::vector<TestStep> steps, int intervalMs);
    void advanceTest();
    void stopTest(bool writeOff = true, bool report = true);
    void addressChanged(qint64 address);
    void assignmentChanged(BusLine &line, const QString &pin);
    void refreshControls();
    void reportStatus();
    void log(const QString &text, bool warning = false);

    QString _testName;
};
