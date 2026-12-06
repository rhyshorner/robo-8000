// src/motor/motor.cpp
#include "motor.h"
#include <Arduino.h>
#include <driver/gpio.h>

#include "../config/hardware_pins.h"

// ---- CONFIG ----
namespace {
using namespace HardwarePins;

constexpr int kLeftIn1Channel = 0;
constexpr int kLeftIn2Channel = 1;
constexpr int kRightIn1Channel = 2;
constexpr int kRightIn2Channel = 3;
bool leftMotorReversed = false;
bool rightMotorReversed = false;
bool motorsReady = false;
constexpr int kMotorPins[] = {kLeftIn1, kLeftIn2, kRightIn1, kRightIn2};

int channelForPin(int pin) {
    switch (pin) {
        case kLeftIn1: return kLeftIn1Channel;
        case kLeftIn2: return kLeftIn2Channel;
        case kRightIn1: return kRightIn1Channel;
        default: return kRightIn2Channel;
    }
}

void detachMotorPwm(int pin) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcDetach(pin);
#else
    ledcDetachPin(pin);
#endif
}

bool attachMotorPwm(int pin) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    if (!ledcAttach(pin, kMotorPwmFreq, kMotorPwmResolutionBits)) return false;
    if (ledcWrite(pin, 0)) return true;
    detachMotorPwm(pin);
    return false;
#else
    const int channel = channelForPin(pin);
    if (ledcSetup(channel, kMotorPwmFreq, kMotorPwmResolutionBits) == 0) return false;
    ledcWrite(channel, 0);
    ledcAttachPin(pin, channel);
    return true;
#endif
}

void writeMotorPwm(int pin, int duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(pin, duty);
#else
    ledcWrite(channelForPin(pin), duty);
#endif
}
}

// ---- INIT ----
bool initMotors() {
    for (int pin : kMotorPins) {
        if (!GPIO_IS_VALID_OUTPUT_GPIO(pin)) return false;
    }
    for (int pin : kMotorPins) {
        gpio_set_level(static_cast<gpio_num_t>(pin), 0);
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }

    for (int pin : kMotorPins) {
        if (attachMotorPwm(pin)) continue;
        for (int attachedPin : kMotorPins) {
            if (attachedPin == pin) break;
            writeMotorPwm(attachedPin, 0);
            detachMotorPwm(attachedPin);
            pinMode(attachedPin, OUTPUT);
            digitalWrite(attachedPin, LOW);
        }
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
        return false;
    }
    motorsReady = true;
    return true;
}

bool areMotorsReady() {
    return motorsReady;
}

void setMotorInversion(bool leftReversed, bool rightReversed) {
    leftMotorReversed = leftReversed;
    rightMotorReversed = rightReversed;
}

// ---- CORE ----
static void drive(int pin1, int pin2, int speed) {
    speed = constrain(speed, -255, 255);

    if (speed > 0) {
        writeMotorPwm(pin1, speed);
        writeMotorPwm(pin2, 0);
    } else if (speed < 0) {
        writeMotorPwm(pin1, 0);
        writeMotorPwm(pin2, -speed);
    } else {
        writeMotorPwm(pin1, 0);
        writeMotorPwm(pin2, 0);
    }
}

void setMotor(MotorSide side, int speed) {
    if (!motorsReady) return;
    if ((side == LEFT && leftMotorReversed) || (side == RIGHT && rightMotorReversed)) {
        speed = -speed;
    }

    if (side == LEFT) {
        drive(kLeftIn1, kLeftIn2, speed);
    } else {
        drive(kRightIn1, kRightIn2, speed);
    }
}

// ---- HELPERS ----
void stopMotors() {
    setMotor(LEFT, 0);
    setMotor(RIGHT, 0);
}

void brakeMotors() {
    if (!motorsReady) return;
    // both HIGH = brake for most H-bridges
    writeMotorPwm(kLeftIn1, 255);
    writeMotorPwm(kLeftIn2, 255);
    writeMotorPwm(kRightIn1, 255);
    writeMotorPwm(kRightIn2, 255);
}

void setTank(int left, int right) {
    setMotor(LEFT, left);
    setMotor(RIGHT, right);
}

// linear: forward/back (-1 → 1)
// angular: turn (-1 → 1)
void setArcade(float linear, float angular) {
    float left = linear + angular;
    float right = linear - angular;

    // normalize
    float maxMag = max(abs(left), abs(right));
    if (maxMag > 1.0f) {
        left /= maxMag;
        right /= maxMag;
    }

    setTank(left * 255, right * 255);
}
