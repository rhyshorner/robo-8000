#pragma once

namespace HardwarePins {

// Motor driver GPIO assignments.
constexpr int kLeftIn1 = 18;
constexpr int kLeftIn2 = 19;
constexpr int kRightIn1 = 21;
constexpr int kRightIn2 = 22;

constexpr int kModeSwitchPin = 33;
constexpr int kModeLedPin = 2;
constexpr int kDefaultPulsePin = 25;
constexpr int kDefaultTogglePin = 4;
constexpr int kDefaultHoldPin = 5;

inline bool isActionOutputPin(int pin) {
    if (pin == kLeftIn1 || pin == kLeftIn2 ||
        pin == kRightIn1 || pin == kRightIn2 ||
        pin == kModeSwitchPin || pin == kModeLedPin) return false;

    // Classic ESP32 board policy. Preserve the existing GPIO5 connection.
    switch (pin) {
        case 4: case 5: case 13: case 14: case 18: case 19: case 21: case 22:
        case 23: case 25: case 26: case 27: case 32: case 33:
            return true;
        default:
            return false;
    }
}

inline bool areActionOutputPinsValid(int pulse, int toggle, int hold) {
    return pulse != toggle && pulse != hold && toggle != hold &&
           isActionOutputPin(pulse) && isActionOutputPin(toggle) && isActionOutputPin(hold);
}

// Shared motor PWM setup.
constexpr int kMotorPwmFreq = 20000;
constexpr int kMotorPwmResolutionBits = 8;  // 0-255

}  // namespace HardwarePins
