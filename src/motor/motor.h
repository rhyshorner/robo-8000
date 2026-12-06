// src/motor/motor.h
#pragma once

#include <stdint.h>

enum MotorSide {
    LEFT = 0,
    RIGHT = 1
};

// Speed: -255 → +255
bool initMotors();
bool areMotorsReady();
void setMotorInversion(bool leftReversed, bool rightReversed);
void setMotor(MotorSide side, int speed);

// Helpers
void stopMotors();
void brakeMotors();
void setTank(int left, int right);
void setArcade(float linear, float angular);
