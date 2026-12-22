#include <systemsignals.h>

#include "lightapp.h"

int main(int argc, char *argv[])
{
    // Quit cleanly on these signals so ~LightApp() switches the LEDs off
    // (same as the IDS "Basic" example).
    IDS::Utils::catchSignalsAndQuit({SIGQUIT, SIGINT, SIGTERM, SIGHUP});

    LightApp app{argc, argv};
    return app.exec();
}
