#include "software_pwm.h"

#include <chrono>

using Clock = std::chrono::steady_clock;
using std::chrono::microseconds;

int onTimeUs(int frequencyHz, int dutyPercent)
{
    const int periodUs = 1000000 / frequencyHz;
    return periodUs * dutyPercent / 100;
}

SoftwarePwm::SoftwarePwm(DigitalOutput& output1, DigitalOutput& output2)
    : m_outputs{&output1, &output2}
{
}

SoftwarePwm::~SoftwarePwm()
{
    stop();
}

void SoftwarePwm::setConfig(const LightConfig& config)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_config = config;
}

void SoftwarePwm::start()
{
    if (m_running)
        return;
    m_running = true;
    m_thread = std::thread(&SoftwarePwm::run, this);
}

void SoftwarePwm::stop()
{
    m_running = false;
    if (m_thread.joinable())
        m_thread.join();
    m_outputs[0]->set(false);
    m_outputs[1]->set(false);
}

void SoftwarePwm::run()
{
    Clock::time_point periodStart = Clock::now();

    while (m_running) {
        LightConfig config;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            config = m_config;
        }

        const int periodUs = 1000000 / config.frequencyHz;
        const int onUs[2] = {onTimeUs(config.frequencyHz, effectiveDuty(config, 0)),
                             onTimeUs(config.frequencyHz, effectiveDuty(config, 1))};

        // Start of the period: switch on every output that has an on-time.
        m_outputs[0]->set(onUs[0] > 0);
        m_outputs[1]->set(onUs[1] > 0);

        // Switch the outputs off again, the one with the shorter on-time first.
        const int first = (onUs[0] <= onUs[1]) ? 0 : 1;
        const int order[2] = {first, 1 - first};
        for (int output : order) {
            if (onUs[output] > 0 && onUs[output] < periodUs) {
                std::this_thread::sleep_until(periodStart + microseconds(onUs[output]));
                m_outputs[output]->set(false);
            }
        }

        // Wait for the next period. If the thread was blocked for more than a
        // whole period (CPU busy), start again from now instead of catching up.
        periodStart += microseconds(periodUs);
        if (Clock::now() > periodStart + microseconds(periodUs))
            periodStart = Clock::now();
        std::this_thread::sleep_until(periodStart);
    }
}
