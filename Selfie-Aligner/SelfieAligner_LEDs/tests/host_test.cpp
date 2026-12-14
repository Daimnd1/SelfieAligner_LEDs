// host_test.cpp -- runs on a normal PC, no camera needed.
// Simulates the two I2C lines, decodes the frames the driver produces, and
// checks them against the PCF8574 datasheet (SCPS068K) timing minimums.
//
// Build & run:  g++ -std=c++11 -Wall -Wextra -I.. -o host_test host_test.cpp && ./host_test

#include "pcf8574_led.hpp"
#include <cstdio>
#include <cstdlib>
#include <vector>

struct Frame { std::vector<unsigned> bits; bool stopped; };

class BusModel : public led::I2cLines {
public:
    BusModel() : sda_(true), scl_(true), t_(0), inFrame_(false),
                 tFall_(-1), tRise_(-1), tStop_(-1000), errors_(0) {}

    void setSda(bool high) override {
        if (high == sda_) return;
        if (scl_) {                       // SDA changed while SCL high
            if (!high) {                  // falling = START
                if (tStop_ >= 0 && t_ - tStop_ < 4.7) fail("bus free time < 4.7 us");
                frames_.push_back(Frame{{}, false});
                inFrame_ = true;
            } else {                      // rising = STOP
                if (!inFrame_) fail("STOP without START");
                else {
                    // A STOP is preceded by one SCL rising edge (SDA low). A real
                    // receiver aborts that partial bit when the STOP arrives, so
                    // it is not part of the data: 9 bits per byte + 1 stray edge.
                    std::vector<unsigned>& b = frames_.back().bits;
                    if (b.size() % 9 == 1) b.pop_back();
                    frames_.back().stopped = true;
                }
                inFrame_ = false;
                tStop_ = t_;
            }
        }
        sda_ = high;
    }

    void setScl(bool high) override {
        if (high == scl_) return;
        scl_ = high;
        if (high) {                       // rising edge: sample data
            if (tFall_ >= 0 && t_ - tFall_ < 4.7) fail("SCL low time < 4.7 us");
            tRise_ = t_;
            if (inFrame_) frames_.back().bits.push_back(sda_ ? 1u : 0u);
        } else {                          // falling edge
            if (tRise_ >= 0 && t_ - tRise_ < 4.0) fail("SCL high time < 4.0 us");
            tFall_ = t_;
        }
    }

    void delayUs(unsigned us) override { t_ += us; }

    bool sda() const { return sda_; }
    bool scl() const { return scl_; }
    double now() const { return t_; }
    const std::vector<Frame>& frames() const { return frames_; }
    int errors() const { return errors_; }
    void clear() { frames_.clear(); }

private:
    bool sda_, scl_;
    double t_;
    bool inFrame_;
    double tFall_, tRise_, tStop_;
    int errors_;
    std::vector<Frame> frames_;

    void fail(const char* msg) {
        ++errors_;
        std::printf("  TIMING/PROTOCOL VIOLATION: %s (t=%.1f us)\n", msg, t_);
    }
};

static unsigned byteAt(const Frame& f, int idx) {   // idx 0 = address, 1 = data
    unsigned v = 0;
    for (int i = 0; i < 8; ++i) v = (v << 1) | f.bits[idx * 9 + i];
    return v;
}

static int checks = 0, failures = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf("  FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static void expectWrite(BusModel& bus, unsigned addrWrite, unsigned wire, const char* name) {
    const std::vector<Frame>& fr = bus.frames();
    CHECK(fr.size() == 1, "%s: expected 1 frame, got %zu", name, fr.size());
    if (fr.size() != 1) return;
    CHECK(fr[0].stopped, "%s: frame not terminated by STOP", name);
    CHECK(fr[0].bits.size() == 18, "%s: expected 18 clocked bits, got %zu", name, fr[0].bits.size());
    if (fr[0].bits.size() != 18) return;
    CHECK(byteAt(fr[0], 0) == addrWrite, "%s: address byte 0x%02X, expected 0x%02X",
          name, byteAt(fr[0], 0), addrWrite);
    CHECK(byteAt(fr[0], 1) == wire, "%s: data byte 0x%02X, expected 0x%02X",
          name, byteAt(fr[0], 1), wire);
    CHECK(fr[0].bits[8] == 1 && fr[0].bits[17] == 1,
          "%s: SDA must be released (high) during ACK slots", name);
}

int main() {
    BusModel bus;
    led::Pcf8574Leds leds(bus);              // address 0x20 -> write byte 0x40

    std::printf("1. begin(): all LEDs off\n");
    leds.begin();
    expectWrite(bus, 0x40, 0xFF, "begin");
    bus.clear();

    std::printf("2. walking-1 pattern, one LED at a time\n");
    for (int n = 0; n < 8; ++n) {
        leds.setPattern(static_cast<uint8_t>(1u << n));
        char name[32]; std::snprintf(name, sizeof name, "LED %d", n);
        expectWrite(bus, 0x40, static_cast<unsigned>(~(1u << n)) & 0xFF, name);
        bus.clear();
    }

    std::printf("3. all on / all off\n");
    leds.setPattern(0xFF); expectWrite(bus, 0x40, 0x00, "all on");  bus.clear();
    leds.setPattern(0x00); expectWrite(bus, 0x40, 0xFF, "all off"); bus.clear();

    std::printf("4. unchanged pattern is not re-sent; force re-sends\n");
    leds.setPattern(0x0F); bus.clear();
    leds.setPattern(0x0F);
    CHECK(bus.frames().empty(), "unchanged pattern produced traffic");
    leds.setPattern(0x0F, true);
    CHECK(bus.frames().size() == 1, "force did not re-send");
    bus.clear();

    std::printf("5. other address (A2A1A0 = 101 -> 0x25 -> write byte 0x4A)\n");
    led::Pcf8574Leds leds2(bus, 0x25);
    leds2.setPattern(0xAA);
    expectWrite(bus, 0x4A, 0x55, "addr 0x25");
    bus.clear();

    std::printf("6. pattern() reports what was last written\n");
    leds.setPattern(0x3C);
    CHECK(leds.pattern() == 0x3C, "pattern() = 0x%02X", leds.pattern());


    std::printf("7. address handling: validation, change, refusal leaves bus untouched\n");
    {
        led::Pcf8574Leds d(bus);
        CHECK(d.setAddress(0x27) && d.address() == 0x27, "setAddress(0x27) failed");
        CHECK(!d.setAddress(0x1F) && d.address() == 0x27, "0x1F must be refused");
        CHECK(!d.setAddress(0x28) && d.address() == 0x27, "0x28 must be refused");
        CHECK(!led::Pcf8574Leds::isValidAddress(0x38), "0x38 is PCF8574A range, not valid");
        bus.clear();
        d.setPattern(0x80);
        expectWrite(bus, 0x4E, 0x7F, "addr 0x27");
        bus.clear();

        led::Pcf8574Leds bad(bus, 0x50);      // constructed with an invalid address
        CHECK(!bad.setPattern(0xFF) && !bad.begin() && !bad.allOff(),
              "invalid address must refuse every write");
        CHECK(bus.frames().empty(), "refused write produced bus traffic");
    }

    std::printf("8. changing address / invalidate() forces the next write\n");
    {
        led::Pcf8574Leds d(bus);
        d.setPattern(0x20); bus.clear();
        d.setAddress(0x21);
        d.setPattern(0x20);                   // same pattern, new chip -> must send
        expectWrite(bus, 0x42, 0xDF, "after address change");
        bus.clear();
        d.setPattern(0x20);
        CHECK(bus.frames().empty(), "unchanged pattern re-sent without invalidate");
        d.invalidate();
        d.setPattern(0x20);
        CHECK(bus.frames().size() == 1, "invalidate() did not force a re-send");
        bus.clear();
    }

    std::printf("9. allOff() is ALWAYS sent (blind write: never trust the cache)\n");
    {
        led::Pcf8574Leds d(bus);
        d.setPattern(0x00); bus.clear();      // cache already says "off"
        CHECK(d.allOff(), "allOff refused");
        expectWrite(bus, 0x40, 0xFF, "allOff when already off");
        bus.clear();
    }

    std::printf("10. rio LED channels: Red=P7, X=P6, O=P5 produce the app's expected bytes\n");
    {
        led::Pcf8574Leds d(bus);
        const unsigned masks[]  = {0x80, 0x40, 0x20, 0xC0, 0xA0, 0x60, 0xE0, 0x00};
        const unsigned wires[]  = {0x7F, 0xBF, 0xDF, 0x3F, 0x5F, 0x9F, 0x1F, 0xFF};
        for (int i = 0; i < 8; ++i) {
            d.setPattern(static_cast<uint8_t>(masks[i]), true);
            char name[32]; std::snprintf(name, sizeof name, "mask 0x%02X", masks[i]);
            expectWrite(bus, 0x40, wires[i], name);
            bus.clear();
        }
    }

    std::printf("11. both lines released after a transaction; slow app timing is legal\n");
    {
        led::Pcf8574Leds d(bus, 0x20, 1000);  // deployed app default: 1000 us half-period
        d.setPattern(0x80, true);
        CHECK(bus.sda() && bus.scl(), "bus not idle-high after write");
        expectWrite(bus, 0x40, 0x7F, "1000 us half-period");
        const double t0 = bus.now();
        bus.clear();
        d.setPattern(0x40, true);
        // 2 bytes * 9 clocks * 2 phases + start(2) + stop(3) half-periods = 41
        CHECK(bus.now() - t0 >= 41 * 1000.0 - 1, "transaction shorter than expected: %.0f us", bus.now() - t0);
        d.setHalfPeriodUs(250);
        CHECK(d.halfPeriodUs() == 250, "setHalfPeriodUs");
        bus.clear();
    }

    CHECK(bus.errors() == 0, "%d timing/protocol violations on the simulated bus", bus.errors());

    std::printf("\n%d checks, %d failed, %d bus violations\n", checks, failures, bus.errors());
    return (failures == 0 && bus.errors() == 0) ? 0 : 1;
}
