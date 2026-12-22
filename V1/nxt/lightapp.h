#ifndef LIGHTAPP_H
#define LIGHTAPP_H

#include <action.h>
#include <vapp.h>

#include <QString>

#include <memory>

#include "light_config.h"
#include "nxtdigitaloutput.h"
#include "software_pwm.h"

// Vision app that controls the LEDs. It reads selfie_light.ini when it starts
// and when "Reload light config" is pressed in IDS NXT cockpit.
class LightApp : public IDS::NXT::VApp
{
    Q_OBJECT

public:
    LightApp(int &argc, char **argv);
    ~LightApp() override;

protected slots:
    void imageAvailable(std::shared_ptr<IDS::NXT::Hardware::Image> image) override;
    void abortVision() override;

private slots:
    void reloadConfig();

private:
    NxtDigitalOutput m_out1;
    NxtDigitalOutput m_out2;
    SoftwarePwm m_pwm;
    LightConfig m_config;
    QString m_configPath;
    std::shared_ptr<IDS::NXT::Action> m_reloadAction;
};

#endif // LIGHTAPP_H
