// Include the own header
#include "myvision.h"

// Include Qt headers
#include <QImage>
#include <QLoggingCategory>

// to enable/disable specific log messages edit qtlogging.ini
static QLoggingCategory lc{"myvapp.myvision"};

void MyVision::process() {
    auto img = image();

    qCDebug(lc) << "process image: " << img->key();

    // do something

    img->visionOK("", "");
}

void MyVision::abort() {
    // Call the base class
    Vision::abort();
}
