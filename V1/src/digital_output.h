#pragma once

// One digital output of the camera (Opto OUT 1 or Opto OUT 2).
// On the camera this is NxtDigitalOutput (nxt/), on a PC it is SimulatedOutput.
class DigitalOutput
{
public:
    virtual ~DigitalOutput() = default;
    virtual void set(bool on) = 0;
};
