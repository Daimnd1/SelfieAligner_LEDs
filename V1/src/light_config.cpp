#include "light_config.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace {

std::string trim(const std::string& s)
{
    const char* spaces = " \t\r\n";
    const auto begin = s.find_first_not_of(spaces);
    if (begin == std::string::npos)
        return "";
    const auto end = s.find_last_not_of(spaces);
    return s.substr(begin, end - begin + 1);
}

bool toInt(const std::string& text, int& value)
{
    if (text.empty())
        return false;
    char* end = nullptr;
    const long number = std::strtol(text.c_str(), &end, 10);
    if (*end != '\0')
        return false;
    value = static_cast<int>(number);
    return true;
}

} // namespace

bool parseLightConfig(const std::string& text, LightConfig& config, std::vector<std::string>& errors)
{
    LightConfig result = config;

    struct Setting
    {
        std::string name;   // "section.key"
        int* value;
        int min;
        int max;
    };
    // Frequency limits: below 100 Hz the light flickers. Above ~2 kHz the
    // software PWM is not accurate any more (check with selfie_light_demo).
    const Setting settings[] = {
        {"pwm.frequency_hz", &result.frequencyHz, 100, 2000},
        {"pwm.max_duty_percent", &result.maxDutyPercent, 0, 100},
        {"output1.intensity_percent", &result.intensityPercent[0], 0, 100},
        {"output2.intensity_percent", &result.intensityPercent[1], 0, 100},
    };

    std::istringstream in(text);
    std::string line;
    std::string section;
    int lineNumber = 0;
    const size_t errorsBefore = errors.size();

    while (std::getline(in, line)) {
        lineNumber++;
        line = trim(line.substr(0, line.find_first_of(";#")));   // remove comments
        if (line.empty())
            continue;

        const std::string where = "line " + std::to_string(lineNumber) + ": ";

        if (line.front() == '[' && line.back() == ']') {
            section = trim(line.substr(1, line.size() - 2));
            continue;
        }

        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            errors.push_back(where + "expected 'key = value'");
            continue;
        }

        const std::string name = section + "." + trim(line.substr(0, equals));
        const std::string valueText = trim(line.substr(equals + 1));

        auto setting = std::find_if(std::begin(settings), std::end(settings),
                                    [&](const Setting& s) { return s.name == name; });
        if (setting == std::end(settings)) {
            errors.push_back(where + "unknown setting '" + name + "'");
            continue;
        }

        int value = 0;
        if (!toInt(valueText, value)) {
            errors.push_back(where + "'" + valueText + "' is not a whole number");
            continue;
        }
        if (value < setting->min || value > setting->max) {
            errors.push_back(where + name + " must be between " + std::to_string(setting->min) +
                             " and " + std::to_string(setting->max));
            continue;
        }
        *setting->value = value;
    }

    if (errors.size() != errorsBefore)
        return false;

    config = result;
    return true;
}

bool loadLightConfig(const std::string& path, LightConfig& config, std::vector<std::string>& errors)
{
    std::ifstream file(path);
    if (!file) {
        errors.push_back("cannot open " + path);
        return false;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return parseLightConfig(buffer.str(), config, errors);
}

int effectiveDuty(const LightConfig& config, int output)
{
    return std::min(config.intensityPercent[output], config.maxDutyPercent);
}
