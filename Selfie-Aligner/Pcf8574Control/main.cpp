#include <systemsignals.h>
#include "pcf8574control.h"

int main(int argc, char *argv[])
{
    IDS::Utils::catchSignalsAndQuit({SIGQUIT, SIGINT, SIGTERM, SIGHUP});
    Pcf8574Control app(argc, argv);
    return app.exec();
}
