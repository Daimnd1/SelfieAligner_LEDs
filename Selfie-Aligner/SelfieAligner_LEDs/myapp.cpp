// Include the own header
#include "myapp.h"

// Include Qt headers
#include <QLoggingCategory>

// to enable/disable specific log messages edit qtlogging.ini
static QLoggingCategory lc{"myvapp.myapp"};

MyApp::MyApp(int& argc, char** argv)
    : IDS::NXT::VApp{argc, argv}
    , _engine{_resultcollection} {
    // at this point all result sources must be created.
    _resultcollection.createSource("visionduration", IDS::NXT::ResultType::String);
    _resultcollection.createSinglePartSource("visionduration_singlepart", IDS::NXT::ResultType::Integer);
}

void MyApp::imageAvailable(std::shared_ptr<IDS::NXT::Hardware::Image> image) {
    _engine.handleImage(image);
}

void MyApp::abortVision() {
    _engine.abortVision();
}

void MyApp::prepareTermination() {
    // Switch all LEDs off and release the bus lines before the framework shuts down
    _leds.shutdown();
    IDS::NXT::VApp::prepareTermination();
}
