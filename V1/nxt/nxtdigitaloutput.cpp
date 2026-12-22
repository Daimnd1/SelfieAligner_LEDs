#include "nxtdigitaloutput.h"

NxtDigitalOutput::NxtDigitalOutput(int optoOut)
    : m_optoOut(optoOut)
{
}

void NxtDigitalOutput::set(bool on)
{
    // TODO: switch Opto OUT m_optoOut on/off with the IDS NXT API.
    // The function is not in the public examples; look it up in the API
    // reference of the Vision App Creator. It is called from the PWM thread
    // up to 2 x frequency_hz times per second, so it must be fast.
    (void)on;
}
