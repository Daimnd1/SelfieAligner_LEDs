#pragma once

#include "digital_output.h"
#include "light_config.h"

#include <atomic>
#include <mutex>
#include <thread>

// On-time of one PWM period in microseconds.
int onTimeUs(int frequencyHz, int dutyPercent);

// Generates the PWM signal for the two LED outputs in its own thread.
// The camera outputs can only be switched on and off, so the PWM is made in
// software: switch on at the start of each period, sleep, switch off.
class SoftwarePwm
{
public:
    SoftwarePwm(DigitalOutput& output1, DigitalOutput& output2);
    ~SoftwarePwm();

    // Can be called while the PWM is running. Used from the next period.
    void setConfig(const LightConfig& config);

    void start();
    void stop();   // also switches both outputs off

private:
    void run();

    DigitalOutput* m_outputs[2];
    std::mutex m_mutex;
    LightConfig m_config;
    std::atomic<bool> m_running{false};
    std::thread m_thread;
};
