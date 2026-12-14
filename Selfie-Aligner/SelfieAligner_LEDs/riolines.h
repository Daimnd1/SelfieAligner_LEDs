// riolines.h
//
// The only place where the portable PCF8574 core (pcf8574_led.hpp) touches the
// IDS NXT rio. Adapts two IDS::NXT::ConfigurableGPIO outputs to led::I2cLines.
//
// Polarity (verified by the original Pcf8574Control app, to be proven on a scope):
//   ConfigurableGPIO::set(true)  = optocoupler conducts = bus line pulled LOW
//   ConfigurableGPIO::set(false) = optocoupler open     = line released (pull-up -> HIGH)
// This requires NORMAL (non-inverted) output polarity in Cockpit and the external
// open-collector wiring with pull-ups described in README.md.
//
// Pin assignment is done by the user in Cockpit; this code never calls
// setAssignedPin() (the SDK stores assignments in permanent memory).
#pragma once

#include "pcf8574_led.hpp"
#include <configurablegpio.h>
#include <QThread>

class RioLines : public led::I2cLines
{
public:
    RioLines(IDS::NXT::ConfigurableGPIO &scl, IDS::NXT::ConfigurableGPIO &sda)
        : _scl(scl), _sda(sda) {}

    // Both outputs assigned, and to two different physical pins.
    bool ready() const
    {
        return _scl.isAssigned() && _sda.isAssigned()
            && _scl.assignedPin() != _sda.assignedPin();
    }

    // Release whichever lines are assigned (safe to call at any time).
    void release()
    {
        if (_scl.isAssigned()) _scl.set(false);
        if (_sda.isAssigned()) _sda.set(false);
    }

    void setSda(bool high) override { _sda.set(!high); }
    void setScl(bool high) override { _scl.set(!high); }

    // Sleeps at least `us`; Linux may stretch it, which only slows the clock
    // (the PCF8574 specifies minimum pulse widths and no minimum SCL frequency).
    void delayUs(unsigned us) override { QThread::usleep(us); }

private:
    IDS::NXT::ConfigurableGPIO &_scl;
    IDS::NXT::ConfigurableGPIO &_sda;
};
