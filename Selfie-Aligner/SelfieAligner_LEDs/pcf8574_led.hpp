// pcf8574_led.hpp
//
// Write-only bit-banged I2C master + PCF8574 LED driver.
// Portable C++11, no camera/Qt/SDK dependencies. The only hardware contact is
// the I2cLines interface below (implemented for the rio in riolines.h, and by a
// simulated bus in host_test.cpp).
//
// Wiring assumption (see PCF8574 datasheet, Fig. 8-1):
//   * camera output "SDA line"  -> PCF8574 SDA, with pull-up to Vcc
//   * camera output "SCL line"  -> PCF8574 SCL, with pull-up to Vcc
//   * LEDs wired Vcc -> resistor -> LED -> PCF8574 pin (pin LOW = LED ON)
//
// LIMITS you must know:
//   * Write-only: the camera cannot read the chip's ACK, so a wrong address or
//     a broken wire fails SILENTLY. Everything this class reports is the
//     REQUESTED state, never a measured one.
//   * Do not change the pattern during an exposure.

#pragma once
#include <cstdint>

namespace led {

// ---------------------------------------------------------------------------
// Hardware abstraction.
//
//   setSda(true)  = line HIGH = camera output INACTIVE (pull-up raises line)
//   setSda(false) = line LOW  = camera output ACTIVE   (output pulls line low)
//
// The inversion between "line level" and "camera output active" lives in the
// implementation of this interface, nowhere else.
// ---------------------------------------------------------------------------
class I2cLines {
public:
    virtual ~I2cLines() {}
    virtual void setSda(bool high) = 0;
    virtual void setScl(bool high) = 0;
    // Wait AT LEAST this long. Waiting longer is harmless (the PCF8574 timing
    // table only gives minimum pulse widths and a 100 kHz maximum clock).
    virtual void delayUs(unsigned us) = 0;
};

// ---------------------------------------------------------------------------
// PCF8574 driver. LED n is lit when bit n of the "on mask" is 1; the inversion
// to the chip's active-low wiring is done inside, nowhere else.
// ---------------------------------------------------------------------------
class Pcf8574Leds {
public:
    // PCF8574 (not 8574A) 7-bit addresses: 0x20 + A2A1A0.
    static const uint8_t AddressMin = 0x20;
    static const uint8_t AddressMax = 0x27;
    static bool isValidAddress(unsigned addr7) {
        return addr7 >= AddressMin && addr7 <= AddressMax;
    }

    // halfPeriodUs: duration of each SCL phase. 10 us => about 50 kHz.
    //   Datasheet minimums: SCL high 4 us, SCL low 4.7 us, so keep >= 5.
    //   (The deployed app deliberately runs far slower, see pcf8574control.cpp.)
    explicit Pcf8574Leds(I2cLines& lines, uint8_t addr7 = 0x20,
                         unsigned halfPeriodUs = 10)
        : lines_(lines), addr7_(addr7), half_(halfPeriodUs),
          lastWire_(0xFF), valid_(false) {}

    // ---- configuration ----------------------------------------------------
    // Returns false (and changes nothing) if addr7 is not 0x20..0x27.
    // A changed address makes the cached state unknown (next write is forced).
    bool setAddress(uint8_t addr7) {
        if (!isValidAddress(addr7)) return false;
        if (addr7 != addr7_) { addr7_ = addr7; valid_ = false; }
        return true;
    }
    uint8_t address() const { return addr7_; }
    uint8_t writeByteOnWire() const { return static_cast<uint8_t>(addr7_ << 1); }

    void setHalfPeriodUs(unsigned us) { half_ = us; }
    unsigned halfPeriodUs() const { return half_; }

    // Forget what we believe is on the chip, e.g. after the bus pins were
    // reassigned. The next setPattern() is then always sent.
    void invalidate() { valid_ = false; }

    // ---- operations -------------------------------------------------------
    // Put the bus in its idle state (both lines released) and switch all LEDs
    // off. Returns false if the address is invalid (bus is not touched).
    bool begin() {
        if (!isValidAddress(addr7_)) return false;
        lines_.setSda(true);
        lines_.setScl(true);
        lines_.delayUs(half_ * 2);
        return writeWire(0xFF);   // all pins high = all LEDs off
    }

    // onMask bit n = 1 -> LED n on. Skips the bus transfer if nothing changed
    // unless force is true. Returns false only if the request was REFUSED
    // (invalid address); it can not tell whether the chip really acknowledged.
    bool setPattern(uint8_t onMask, bool force = false) {
        const uint8_t wire = static_cast<uint8_t>(~onMask);
        if (!force && valid_ && wire == lastWire_) return true;
        return writeWire(wire);
    }

    // Always sent, never skipped: the write is blind, so a safety "off" must
    // not rely on a cached belief that the LEDs already are off.
    bool allOff() { return setPattern(0x00, true); }

    // Last pattern SENT (requested), as an on-mask / as the wire byte.
    uint8_t pattern() const { return static_cast<uint8_t>(~lastWire_); }
    uint8_t wire() const { return lastWire_; }
    bool valid() const { return valid_; }

private:
    I2cLines& lines_;
    uint8_t   addr7_;
    unsigned  half_;
    uint8_t   lastWire_;
    bool      valid_;

    bool writeWire(uint8_t wire) {
        if (!isValidAddress(addr7_)) return false;
        start();
        writeByte(static_cast<uint8_t>(addr7_ << 1));  // R/W bit = 0 (write)
        writeByte(wire);                               // P7 is bit 7, P0 is bit 0
        stop();
        lastWire_ = wire;
        valid_ = true;
        return true;
    }

    // SCL is LOW on entry to writeByte and on exit.
    void writeByte(uint8_t b) {
        for (int i = 7; i >= 0; --i) {
            lines_.setSda((b >> i) & 1);
            lines_.delayUs(half_);        // data setup / SCL low time
            lines_.setScl(true);
            lines_.delayUs(half_);        // SCL high time
            lines_.setScl(false);
        }
        // 9th clock = ACK slot. We release SDA and just clock it: the chip may
        // pull SDA low, but we cannot read it, so the ACK is ignored.
        lines_.setSda(true);
        lines_.delayUs(half_);
        lines_.setScl(true);
        lines_.delayUs(half_);
        lines_.setScl(false);
    }

    void start() {
        lines_.setSda(true);
        lines_.setScl(true);
        lines_.delayUs(half_);            // start condition setup (>= 4.7 us)
        lines_.setSda(false);             // START: SDA falls while SCL high
        lines_.delayUs(half_);            // start hold (>= 4 us)
        lines_.setScl(false);
    }

    void stop() {
        lines_.setSda(false);
        lines_.delayUs(half_);
        lines_.setScl(true);
        lines_.delayUs(half_);            // stop setup (>= 4 us)
        lines_.setSda(true);              // STOP: SDA rises while SCL high
        lines_.delayUs(half_);            // bus free time (>= 4.7 us)
    }
};

} // namespace led
