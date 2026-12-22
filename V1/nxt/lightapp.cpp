#include "lightapp.h"

#include <QCoreApplication>
#include <QLoggingCategory>

using namespace IDS::NXT;

static QLoggingCategory lc{"SelfieLight"};

LightApp::LightApp(int &argc, char **argv)
    : VApp{argc, argv}
    , m_out1{1}
    , m_out2{2}
    , m_pwm{m_out1, m_out2}
    , m_reloadAction{std::make_shared<Action>("reloadlightconfig")}
{
    // The ini file is deployed next to the app (DEPLOYFILES in SelfieLight.pro).
    // Check this path on the camera.
    m_configPath = QCoreApplication::applicationDirPath() + "/selfie_light.ini";

    connect(m_reloadAction.get(), &Action::executionDemanded, this, &LightApp::reloadConfig);

    reloadConfig();
    m_pwm.start();
}

LightApp::~LightApp()
{
    m_pwm.stop();   // LEDs off when the app stops
}

void LightApp::imageAvailable(std::shared_ptr<Hardware::Image> image)
{
    Q_UNUSED(image);   // this app does not process images
}

void LightApp::abortVision()
{
}

void LightApp::reloadConfig()
{
    std::vector<std::string> errors;
    if (!loadLightConfig(m_configPath.toStdString(), m_config, errors)) {
        for (const auto &error : errors)
            qCWarning(lc) << QString::fromStdString(error);
        qCWarning(lc) << "selfie_light.ini not applied, keeping the previous settings";
        return;
    }

    m_pwm.setConfig(m_config);
    qCInfo(lc) << "Light config:" << m_config.frequencyHz << "Hz, output1"
               << m_config.intensityPercent[0] << "%, output2" << m_config.intensityPercent[1]
               << "%, max" << m_config.maxDutyPercent << "%";
}
