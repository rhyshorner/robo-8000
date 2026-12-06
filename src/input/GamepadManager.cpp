// src/input/GamepadManager.cpp
#include "GamepadManager.h"

#include <Arduino.h>

ControllerPtr GamepadManager::controllers[BP32_MAX_GAMEPADS] = {nullptr};
ControllerPtr GamepadManager::activeController = nullptr;
bool GamepadManager::waitForControllersToClear = false;

float GamepadManager::clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

float GamepadManager::clamp11(float v) {
    if (v < -1.0f) return -1.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

float GamepadManager::normAxis(int v) {
    return clamp11(v / 512.0f);
}

float GamepadManager::normTrigger(int v) {
    return clamp01(v / 1023.0f);
}

void GamepadManager::onConnectedController(ControllerPtr ctl) {
    for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        if (controllers[i] == nullptr) {
            Serial.printf("[BP32] Connected idx=%d\n", i);
            controllers[i] = ctl;
            return;
        }
    }

    Serial.println("[BP32] No free slot");
}

void GamepadManager::onDisconnectedController(ControllerPtr ctl) {
    if (activeController == ctl) {
        activeController = nullptr;
        waitForControllersToClear = true;
    }
    for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        if (controllers[i] == ctl) {
            Serial.printf("[BP32] Disconnected idx=%d\n", i);
            controllers[i] = nullptr;
            return;
        }
    }
}

void GamepadManager::setup() {
    BP32.setup(&onConnectedController, &onDisconnectedController);
    BP32.enableVirtualDevice(false);

    for (auto& controller : controllers) {
        controller = nullptr;
    }

    Serial.println("[BP32] Ready");
}

void GamepadManager::resetControl() {
    BP32.update();  // Discard reports buffered before the transition completed.
    activeController = nullptr;
    waitForControllersToClear = false;
}

void GamepadManager::selectController() {
    if (activeController && activeController->isConnected() && activeController->isGamepad()) return;
    if (activeController) {
        activeController = nullptr;
        waitForControllersToClear = true;
    }

    ControllerPtr candidate = nullptr;
    bool hasConnectedDevice = false;
    for (auto ctl : controllers) {
        if (!ctl || !ctl->isConnected()) continue;
        hasConnectedDevice = true;
        if (!ctl->isGamepad()) continue;
        if (candidate) return;  // Ambiguous selection.
        candidate = ctl;
    }

    if (!hasConnectedDevice) waitForControllersToClear = false;
    if (!waitForControllersToClear) activeController = candidate;
}

RawInput GamepadManager::read() {
    RawInput input = {};
    input.batteryPercent = -1;

    BP32.update();
    const ControllerPtr previousController = activeController;
    selectController();
    ControllerPtr ctl = activeController;

    input.connected = (ctl != nullptr);
    input.state = input.connected ? ControllerState::Connected : ControllerState::Disconnected;

    if (!ctl) return input;

    // hasData() is per controller and is refreshed by BP32.update().
    // Require a subsequent report after taking ownership.
    input.freshReport = ctl == previousController && ctl->hasData();
    input.leftStickX = normAxis(ctl->axisX());
    input.leftStickY = -normAxis(ctl->axisY());
    input.rightStickX = normAxis(ctl->axisRX());
    input.rightStickY = -normAxis(ctl->axisRY());

    input.leftTrigger = normTrigger(ctl->brake());
    input.rightTrigger = normTrigger(ctl->throttle());

    input.A = ctl->a();
    input.B = ctl->b();
    input.X = ctl->x();
    input.Y = ctl->y();

    input.LB = ctl->l1();
    input.RB = ctl->r1();

    input.leftStickClick = ctl->thumbL();
    input.rightStickClick = ctl->thumbR();

    const uint8_t dpad = ctl->dpad();
    input.dpadUp = dpad & DPAD_UP;
    input.dpadDown = dpad & DPAD_DOWN;
    input.dpadLeft = dpad & DPAD_LEFT;
    input.dpadRight = dpad & DPAD_RIGHT;

    const uint16_t misc = ctl->miscButtons();
    input.start = misc & MISC_BUTTON_START;
    input.back = misc & MISC_BUTTON_SELECT;
    input.guide = misc & MISC_BUTTON_SYSTEM;
    input.batteryPercent = ctl->battery();

    return input;
}

int GamepadManager::readBatteryPercent() {
    if (!activeController) return -1;
    return activeController->battery();
}
