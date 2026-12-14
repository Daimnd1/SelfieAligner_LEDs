#pragma once

// Include framework headers
#include <resultsourcecollection.h>
#include <vapp.h>

// Include local headers
#include "ledcontrol.h"
#include "myengine.h"

/**
 * @brief The app-specific app object
 *
 * The app object serves as central object in the vision app. It's inheritance of VApp gives basic system
 * functionality, such as listing in the REST-Interface / GUI and, probably most importantly allows the
 * usage of interaction elements such as actions, configurables etc.
 */
class MyApp : public IDS::NXT::VApp {
    // This Qt macro is needed for the signal/slot mechanism
    Q_OBJECT

public:
    /**
     * @brief Constructor
     * @param argc count of command line arguments
     * @param argv list of command line arguments
     */
    MyApp(int& argc, char** argv);

protected slots:
    /**
     * @brief Called for new images
     * @param image new image
     *
     * This function is called whenever there's a new image which is to be processed by this vision app.
     * The image is provided as a shared pointer. As long as this pointer is kept alive, the image data will
     * not be overwritten by the framework. For an effective software freerun though, the framework must be
     * told that the image processing is done, which can be done with the methods visionDone, visionOK or
     * visionFailed of the image object. Alternatively, the pointer can simply be destructed, which signalizes
     * that the vision app ignored the image and is nearly equivalent with a call to visionDone.
     */
    void imageAvailable(std::shared_ptr<IDS::NXT::Hardware::Image> image) override;

    /**
     * @brief Called for abort-requests
     *
     * This function is called whenever the framework requires the vision to abort all executing image processing.
     */
    void abortVision() override;

protected:
    /**
     * @brief Called before the app terminates
     *
     * Requests all LEDs off and releases the two bus lines (OUT 1 / OUT 2), then lets the framework continue.
     */
    void prepareTermination() override;

private:
    /**
     * @brief Collection of results
     *
     * This object stores all results of the image processing.
     */
    IDS::NXT::ResultSourceCollection _resultcollection;

    MyEngine _engine;

    /**
     * @brief PCF8574N LED control
     *
     * Owns the Cockpit actions / configurables and drives the Red, X and O LED channels through the
     * two optocoupler outputs. It is independent of the image processing above.
     */
    LedControl _leds;
};
