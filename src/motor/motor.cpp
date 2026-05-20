// src/motor/motor.cpp
#include "motor.h"
#include <Arduino.h>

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

int channelForPin(int pin) {
    switch (pin) {
        case kLeftIn1: return kLeftIn1Channel;
        case kLeftIn2: return kLeftIn2Channel;
        case kRightIn1: return kRightIn1Channel;
        default: return kRightIn2Channel;
    }
}

void attachMotorPwm(int pin) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(pin, kMotorPwmFreq, kMotorPwmResolutionBits);
#else
    const int channel = channelForPin(pin);
    ledcSetup(channel, kMotorPwmFreq, kMotorPwmResolutionBits);
    ledcAttachPin(pin, channel);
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
void initMotors() {
    pinMode(kLeftIn1, OUTPUT);
    pinMode(kLeftIn2, OUTPUT);
    pinMode(kRightIn1, OUTPUT);
    pinMode(kRightIn2, OUTPUT);

    attachMotorPwm(kLeftIn1);
    attachMotorPwm(kLeftIn2);
    attachMotorPwm(kRightIn1);
    attachMotorPwm(kRightIn2);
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
