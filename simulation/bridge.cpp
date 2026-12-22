#include "pcf8574_led.hpp"
#include "software_pwm.h"
#include "simulated_output.h"
#include <iostream>
#include <sstream>
#include <vector>

// One sample per programmed delay. Sample the transmitter on rising SCL.
struct Bus : led::I2cLines {
    bool sda=true, scl=true, active=false, stopped=false;
    std::string clock, data, bits;
    void setSda(bool high) override {
        if(scl && high!=sda) {
            active=!high;
            stopped=high;
            if(active) bits.clear();
        }
        sda=high;
    }
    void setScl(bool high) override {
        if(active && !scl && high) bits+=sda?'1':'0';
        scl=high;
    }
    void delayUs(unsigned us) override {
        clock.append(us/1000,scl?'1':'0');
        data.append(us/1000,sda?'1':'0');
    }
};

int main(int argc,char** argv) {
    if(argc==2) {
        int mask=std::stoi(argv[1]);
        if(mask<0 || mask>7) return 1;
        Bus bus;
        led::Pcf8574Leds driver(bus,0x20,1000);
        if(!driver.begin()) return 2;
        bus.clock.clear();
        bus.data.clear();
        if(!driver.setPattern(mask<<5,true)) return 2;
        // The last rising edge prepares STOP.
        if(!bus.stopped || bus.bits.size()!=19 || bus.bits[8]!='1' || bus.bits[17]!='1') return 2;
        std::cout<<std::stoi(bus.bits.substr(0,8),nullptr,2)<<" "
                 <<std::stoi(bus.bits.substr(9,8),nullptr,2)<<" "<<bus.clock<<" "<<bus.data;
        return 0;
    }
    std::ostringstream ini;
    ini<<std::cin.rdbuf();
    LightConfig cfg;
    if(argc==5) {
        cfg.frequencyHz=std::stoi(argv[1]);
        cfg.maxDutyPercent=std::stoi(argv[2]);
        cfg.intensityPercent[0]=std::stoi(argv[3]);
        cfg.intensityPercent[1]=std::stoi(argv[4]);
        if(cfg.frequencyHz<100 || cfg.frequencyHz>2000 || cfg.maxDutyPercent<0 || cfg.maxDutyPercent>100) return 1;
        for(int x:cfg.intensityPercent) if(x<0 || x>100) return 1;
    }
    std::vector<std::string> errors;
    if(!parseLightConfig(ini.str(),cfg,errors)) {
        for(auto& e:errors) std::cerr<<e<<"\n";
        return 3;
    }
    SimulatedOutput a,b;
    SoftwarePwm pwm(a,b);
    pwm.setConfig(cfg);
    auto start=SimulatedOutput::Clock::now();
    pwm.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    pwm.stop();
    auto end=SimulatedOutput::Clock::now();
    std::cout<<cfg.frequencyHz<<" "<<cfg.maxDutyPercent;
    for(int i:{0,1}) {
        int duty=effectiveDuty(cfg,i);
        std::cout<<" "<<cfg.intensityPercent[i]<<" "<<duty<<" "<<onTimeUs(cfg.frequencyHz,duty);
    }
    std::cout<<" "<<a.measuredDuty(start,end)<<" "<<b.measuredDuty(start,end);
}
