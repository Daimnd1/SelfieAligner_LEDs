// PC demo of the light controller.
// Reads the ini file, runs the PWM on two simulated outputs and prints the
// duty cycle that was really produced.
//
//   selfie_light_demo <file.ini> [seconds]

#include "light_config.h"
#include "simulated_output.h"
#include "software_pwm.h"

#include <cstdio>
#include <cstdlib>
#include <thread>

int main(int argc, char* argv[])
{
    if (argc < 2) {
        std::printf("usage: %s <file.ini> [seconds]\n", argv[0]);
        return 2;
    }
    const int seconds = (argc > 2) ? std::atoi(argv[2]) : 2;

    LightConfig config;
    std::vector<std::string> errors;
    if (!loadLightConfig(argv[1], config, errors)) {
        std::printf("Config rejected:\n");
        for (const auto& error : errors)
            std::printf("  %s\n", error.c_str());
        return 1;
    }

    std::printf("Config OK: %d Hz, max duty %d %%, output1 %d %%, output2 %d %%\n",
                config.frequencyHz, config.maxDutyPercent,
                config.intensityPercent[0], config.intensityPercent[1]);

    SimulatedOutput out1;
    SimulatedOutput out2;
    SoftwarePwm pwm(out1, out2);
    pwm.setConfig(config);

    const auto start = SimulatedOutput::Clock::now();
    pwm.start();
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
    pwm.stop();
    const auto end = SimulatedOutput::Clock::now();

    std::printf("Ran for %d s:\n", seconds);
    std::printf("  output1: expected %d %%, measured %.1f %%\n", effectiveDuty(config, 0),
                out1.measuredDuty(start, end));
    std::printf("  output2: expected %d %%, measured %.1f %%\n", effectiveDuty(config, 1),
                out2.measuredDuty(start, end));
    return 0;
}
