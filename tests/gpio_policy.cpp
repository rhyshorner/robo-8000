// Host check: compile this file with a C++ compiler and run it with assertions enabled.
#include <cassert>

#include "../src/config/hardware_pins.h"

int main() {
    using namespace HardwarePins;
    assert(areActionOutputPinsValid(kDefaultPulsePin, kDefaultTogglePin, kDefaultHoldPin));
    assert(areActionOutputPinsValid(13, 26, 32));

    const int reservedPins[] = {
        kLeftIn1, kLeftIn2, kRightIn1, kRightIn2, kModeSwitchPin, kModeLedPin,
        0, 1, 3, 6, 12, 15, 16, 17, 20, 34, 39, -1, 281
    };
    for (int pin : reservedPins) {
        assert(!areActionOutputPinsValid(pin, kDefaultTogglePin, kDefaultHoldPin));
        assert(!areActionOutputPinsValid(kDefaultPulsePin, pin, kDefaultHoldPin));
        assert(!areActionOutputPinsValid(kDefaultPulsePin, kDefaultTogglePin, pin));
    }
    assert(!areActionOutputPinsValid(25, 25, 5));
    assert(!areActionOutputPinsValid(25, 4, 25));
    assert(!areActionOutputPinsValid(25, 4, 4));
}
