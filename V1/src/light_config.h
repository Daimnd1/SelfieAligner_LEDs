#pragma once

#include <string>
#include <vector>

// LED settings that are read from selfie_light.ini.
struct LightConfig
{
    int frequencyHz = 1000;
    int maxDutyPercent = 80;              // thermal limit for the LEDs (passive cooling)
    int intensityPercent[2] = {50, 50};   // Opto OUT 1, Opto OUT 2
};

// Reads the ini text into config. Keys that are not in the file keep their
// current value. If there is any error the function returns false, config is
// not changed and errors contains one message per problem.
bool parseLightConfig(const std::string& text, LightConfig& config, std::vector<std::string>& errors);

// Same as parseLightConfig, but reads the text from a file.
bool loadLightConfig(const std::string& path, LightConfig& config, std::vector<std::string>& errors);

// Duty cycle that is really used for an output (0 or 1): the intensity, limited by maxDutyPercent.
int effectiveDuty(const LightConfig& config, int output);
