#pragma once

#include "digital_output.h"

#include <chrono>

// Output for testing on a PC. It measures how long it was switched on, so we
// can check that the PWM gives the duty cycle from the ini file.
class SimulatedOutput : public DigitalOutput
{
public:
    using Clock = std::chrono::steady_clock;

    void set(bool on) override
    {
        const auto now = Clock::now();
        if (on && !m_on)
            m_onSince = now;
        if (!on && m_on)
            m_onTime += now - m_onSince;
        m_on = on;
    }

    // Percentage of the time between start and end that the output was on.
    // Call after the PWM has been stopped.
    double measuredDuty(Clock::time_point start, Clock::time_point end) const
    {
        return 100.0 * std::chrono::duration<double>(m_onTime).count() /
               std::chrono::duration<double>(end - start).count();
    }

private:
    bool m_on = false;
    Clock::time_point m_onSince;
    Clock::duration m_onTime{0};
};
