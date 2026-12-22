#ifndef NXTDIGITALOUTPUT_H
#define NXTDIGITALOUTPUT_H

#include "digital_output.h"

// One opto output of the IDS NXT rio (Opto OUT 1 or Opto OUT 2).
class NxtDigitalOutput : public DigitalOutput
{
public:
    explicit NxtDigitalOutput(int optoOut);
    void set(bool on) override;

private:
    int m_optoOut;
};

#endif // NXTDIGITALOUTPUT_H
