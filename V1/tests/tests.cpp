// Unit tests for the light controller. Run: ./selfie_light_tests

#include "light_config.h"
#include "simulated_output.h"
#include "software_pwm.h"

#include <cmath>
#include <cstdio>
#include <thread>

static int failures = 0;

#define CHECK(condition)                                                  \
    do {                                                                  \
        if (!(condition)) {                                               \
            std::printf("FAILED (line %d): %s\n", __LINE__, #condition); \
            failures++;                                                   \
        }                                                                 \
    } while (0)

static void testValidFile()
{
    const std::string text =
        "[pwm]\n"
        "frequency_hz = 500 ; comment\n"
        "max_duty_percent = 90\n"
        "\n"
        "[output1]\n"
        "intensity_percent = 30\n"
        "[output2]\r\n"
        "intensity_percent = 70\r\n";
    LightConfig config;
    std::vector<std::string> errors;
    CHECK(parseLightConfig(text, config, errors));
    CHECK(errors.empty());
    CHECK(config.frequencyHz == 500);
    CHECK(config.maxDutyPercent == 90);
    CHECK(config.intensityPercent[0] == 30);
    CHECK(config.intensityPercent[1] == 70);
}

static void testExampleFileLoads()
{
    LightConfig config;
    std::vector<std::string> errors;
    CHECK(loadLightConfig(SOURCE_DIR "/config/selfie_light.ini", config, errors));
    CHECK(config.intensityPercent[0] == 60);
}

static void testMissingKeyKeepsDefault()
{
    LightConfig config;
    std::vector<std::string> errors;
    CHECK(parseLightConfig("[output1]\nintensity_percent = 20\n", config, errors));
    CHECK(config.intensityPercent[0] == 20);
    CHECK(config.frequencyHz == 1000);
}

static void testInvalidFileIsRejected()
{
    LightConfig config;
    config.intensityPercent[0] = 40;
    std::vector<std::string> errors;

    // one good value and one bad value: nothing may be applied
    CHECK(!parseLightConfig("[output1]\nintensity_percent = 10\n[output2]\nintensity_percent = 60,5\n",
                            config, errors));
    CHECK(errors.size() == 1);
    CHECK(config.intensityPercent[0] == 40);
}

static void testOutOfRange()
{
    LightConfig config;
    std::vector<std::string> errors;
    CHECK(!parseLightConfig("[output1]\nintensity_percent = 120\n", config, errors));
    CHECK(!parseLightConfig("[pwm]\nfrequency_hz = 10\n", config, errors));
}

static void testUnknownKeyIsRejected()
{
    LightConfig config;
    std::vector<std::string> errors;
    CHECK(!parseLightConfig("[output1]\nintensty_percent = 50\n", config, errors));
    CHECK(!parseLightConfig("intensity_percent = 50\n", config, errors));   // no section
}

static void testMissingFile()
{
    LightConfig config;
    std::vector<std::string> errors;
    CHECK(!loadLightConfig("does_not_exist.ini", config, errors));
    CHECK(errors.size() == 1);
}

static void testDutyIsLimitedByMaxDuty()
{
    LightConfig config;
    config.maxDutyPercent = 80;
    config.intensityPercent[0] = 95;
    config.intensityPercent[1] = 40;
    CHECK(effectiveDuty(config, 0) == 80);
    CHECK(effectiveDuty(config, 1) == 40);
}

static void testOnTime()
{
    CHECK(onTimeUs(1000, 60) == 600);
    CHECK(onTimeUs(1000, 0) == 0);
    CHECK(onTimeUs(1000, 100) == 1000);
    CHECK(onTimeUs(500, 25) == 500);
}

static void testPwmProducesConfiguredDuty()
{
    LightConfig config;
    config.frequencyHz = 500;
    config.intensityPercent[0] = 30;
    config.intensityPercent[1] = 70;

    SimulatedOutput out1;
    SimulatedOutput out2;
    SoftwarePwm pwm(out1, out2);
    pwm.setConfig(config);

    const auto start = SimulatedOutput::Clock::now();
    pwm.start();
    std::this_thread::sleep_for(std::chrono::seconds(1));
    pwm.stop();
    const auto end = SimulatedOutput::Clock::now();

    // A few percent tolerance: the PC is not a real-time system.
    CHECK(std::fabs(out1.measuredDuty(start, end) - 30.0) < 5.0);
    CHECK(std::fabs(out2.measuredDuty(start, end) - 70.0) < 5.0);
}

static void testPwmOffAndFullOn()
{
    LightConfig config;
    config.maxDutyPercent = 100;
    config.intensityPercent[0] = 0;
    config.intensityPercent[1] = 100;

    SimulatedOutput out1;
    SimulatedOutput out2;
    SoftwarePwm pwm(out1, out2);
    pwm.setConfig(config);

    const auto start = SimulatedOutput::Clock::now();
    pwm.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    pwm.stop();
    const auto end = SimulatedOutput::Clock::now();

    CHECK(out1.measuredDuty(start, end) == 0.0);
    CHECK(out2.measuredDuty(start, end) > 95.0);
}

int main()
{
    testValidFile();
    testExampleFileLoads();
    testMissingKeyKeepsDefault();
    testInvalidFileIsRejected();
    testOutOfRange();
    testUnknownKeyIsRejected();
    testMissingFile();
    testDutyIsLimitedByMaxDuty();
    testOnTime();
    testPwmProducesConfiguredDuty();
    testPwmOffAndFullOn();

    if (failures == 0)
        std::printf("All tests passed\n");
    return failures == 0 ? 0 : 1;
}
