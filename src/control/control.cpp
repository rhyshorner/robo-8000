// src/control/control.cpp
#include <Arduino.h>
#include <driver/gpio.h>
#include <string.h>

#include "control.h"
#include "../config/hardware_pins.h"
#include "../system/types.h"
#include "../input/input.h"
#include "../mapping/mapping.h"
#include "../config/preferences_storage.h"
#include "../utils/log.h"
#include "../motor/motor.h"

RawInput input;
Intent currentIntent;
static ControllerState lastState = ControllerState::Disconnected;

namespace {
constexpr uint32_t kControllerTimeoutMs = 500;
bool controlArmed = false;
bool auxOutputsReady = false;
uint32_t lastReportMs = 0;

// Edge detection + output state memory for GPIO actions.
bool lastPulseAction = false;
bool lastToggleAction = false;
bool togglePinState = false;
bool pulseActive = false;
uint32_t pulseStartedMs = 0;
bool inputSnapshotLoggingEnabled = true;
bool buttonChangeLoggingEnabled = false;
bool intentLoggingEnabled = false;
bool batteryLoggingEnabled = false;

void appendToken(char* buffer, size_t size, bool& hasAny, const char* token) {
    if (!token || !buffer || size == 0) return;
    if (hasAny) {
        strncat(buffer, ",", size - strlen(buffer) - 1);
    }
    strncat(buffer, token, size - strlen(buffer) - 1);
    hasAny = true;
}

void buildPressedButtonsText(const RawInput& in, char* out, size_t outSize) {
    if (!out || outSize == 0) return;
    out[0] = '\0';
    bool hasAny = false;

    if (in.A) appendToken(out, outSize, hasAny, "A");
    if (in.B) appendToken(out, outSize, hasAny, "B");
    if (in.X) appendToken(out, outSize, hasAny, "X");
    if (in.Y) appendToken(out, outSize, hasAny, "Y");
    if (in.LB) appendToken(out, outSize, hasAny, "LB");
    if (in.RB) appendToken(out, outSize, hasAny, "RB");
    if (in.leftStickClick) appendToken(out, outSize, hasAny, "L3");
    if (in.rightStickClick) appendToken(out, outSize, hasAny, "R3");
    if (in.dpadUp) appendToken(out, outSize, hasAny, "DPadUp");
    if (in.dpadDown) appendToken(out, outSize, hasAny, "DPadDown");
    if (in.dpadLeft) appendToken(out, outSize, hasAny, "DPadLeft");
    if (in.dpadRight) appendToken(out, outSize, hasAny, "DPadRight");
    if (in.start) appendToken(out, outSize, hasAny, "Start");
    if (in.back) appendToken(out, outSize, hasAny, "Back");
    if (in.guide) appendToken(out, outSize, hasAny, "Guide");

    if (!hasAny) {
        strlcpy(out, "(none)", outSize);
    }
}
}

const char* controllerStateToString(ControllerState state) {
    switch (state) {
        case ControllerState::Disconnected: return "Disconnected";
        case ControllerState::Connecting: return "Connecting";
        case ControllerState::Connected: return "Connected";
        default: return "Unknown";
    }
}

void initControl() {
    initPreferencesStorage();
    const AppConfig appConfig = loadPreferencesConfig();

    initMapping(appConfig.mappingJson.c_str());

    const MappingConfig& mapCfg = getMappingConfig();
    setMotorInversion(mapCfg.leftMotorReversed, mapCfg.rightMotorReversed);
    if (!HardwarePins::areActionOutputPinsValid(mapCfg.pulsePin, mapCfg.togglePin, mapCfg.holdPin) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(mapCfg.pulsePin) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(mapCfg.togglePin) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(mapCfg.holdPin)) {
        log(ERROR, "Invalid action GPIO assignments; control disabled");
        return;
    }

    const uint8_t actionPins[] = {mapCfg.pulsePin, mapCfg.togglePin, mapCfg.holdPin};
    for (uint8_t pin : actionPins) {
        gpio_set_level(static_cast<gpio_num_t>(pin), 0);
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }
    auxOutputsReady = true;
    shutdownOutputs();

    logf(INFO, "pulse=%u toggle=%u hold=%u", mapCfg.pulsePin, mapCfg.togglePin, mapCfg.holdPin);
}

void shutdownOutputs() {
    stopMotors();
    if (auxOutputsReady) {
        const MappingConfig& mapCfg = getMappingConfig();
        digitalWrite(mapCfg.pulsePin, LOW);
        digitalWrite(mapCfg.togglePin, LOW);
        digitalWrite(mapCfg.holdPin, LOW);
    }
    lastPulseAction = false;
    lastToggleAction = false;
    togglePinState = false;
    pulseActive = false;
    pulseStartedMs = 0;
    currentIntent = {};
    currentIntent.stop = true;
    resetMappingFilters();
    controlArmed = false;
    lastReportMs = 0;
}

static void logInputs() {
    // Log only state transitions to avoid serial spam.
    if (input.state != lastState) {
        logf(INFO, "Controller state: %s", controllerStateToString(input.state));
        lastState = input.state;
    }

    // Readable input diagnostics:
    // - Button names are logged when the pressed-set changes.
    // - A full input snapshot is logged periodically, even when idle.
    static char lastButtonsText[160] = "";
    static unsigned long lastSnapshotMs = 0;
    char buttonsText[160];
    buildPressedButtonsText(input, buttonsText, sizeof(buttonsText));
    if (buttonChangeLoggingEnabled && strcmp(buttonsText, lastButtonsText) != 0) {
        logf(INFO, "Buttons: %s", buttonsText);
    }
    strlcpy(lastButtonsText, buttonsText, sizeof(lastButtonsText));

    const unsigned long nowMs = millis();
    if (inputSnapshotLoggingEnabled && (lastSnapshotMs == 0 || nowMs - lastSnapshotMs >= 250)) {
        lastSnapshotMs = nowMs;
        if (batteryLoggingEnabled) {
            logf(INFO,
                 "Input LX:%+.2f LY:%+.2f RX:%+.2f RY:%+.2f LT:%.2f RT:%.2f Bat:%d%% | "
                 "A:%d B:%d X:%d Y:%d LB:%d RB:%d L3:%d R3:%d U:%d D:%d L:%d R:%d Start:%d Back:%d Guide:%d",
                 input.leftStickX, input.leftStickY, input.rightStickX, input.rightStickY,
                 input.leftTrigger, input.rightTrigger, input.batteryPercent, input.A, input.B,
                 input.X, input.Y, input.LB, input.RB, input.leftStickClick,
                 input.rightStickClick, input.dpadUp, input.dpadDown, input.dpadLeft,
                 input.dpadRight, input.start, input.back, input.guide);
        } else {
            logf(INFO,
                 "Input LX:%+.2f LY:%+.2f RX:%+.2f RY:%+.2f LT:%.2f RT:%.2f | "
                 "A:%d B:%d X:%d Y:%d LB:%d RB:%d L3:%d R3:%d U:%d D:%d L:%d R:%d Start:%d Back:%d Guide:%d",
                 input.leftStickX, input.leftStickY, input.rightStickX, input.rightStickY,
                 input.leftTrigger, input.rightTrigger, input.A, input.B, input.X, input.Y,
                 input.LB, input.RB, input.leftStickClick, input.rightStickClick, input.dpadUp,
                 input.dpadDown, input.dpadLeft, input.dpadRight, input.start, input.back, input.guide);
        }
    }
}

static void outputControl(uint32_t now) {
    const MappingConfig& mapCfg = getMappingConfig();

    // Pulse output: goes HIGH once on button press, then auto-LOW after duration.
    if (currentIntent.pulseAction && !lastPulseAction) {
        digitalWrite(mapCfg.pulsePin, HIGH);
        pulseStartedMs = now;
        pulseActive = true;
    }

    if (pulseActive && now - pulseStartedMs >= mapCfg.pulseDurationMs) {
        digitalWrite(mapCfg.pulsePin, LOW);
        pulseActive = false;
    }

    // Toggle output: flips state only on rising edge.
    if (currentIntent.toggleAction && !lastToggleAction) {
        togglePinState = !togglePinState;
        digitalWrite(mapCfg.togglePin, togglePinState ? HIGH : LOW);
    }

    // Hold output: directly mirrors button state.
    digitalWrite(mapCfg.holdPin, currentIntent.holdAction ? HIGH : LOW);

    // Store current states for next-loop edge detection.
    lastPulseAction = currentIntent.pulseAction;
    lastToggleAction = currentIntent.toggleAction;

    // Drive motors from intent
    if (currentIntent.stop) {
        stopMotors();
    } else {
        setArcade(currentIntent.linear, currentIntent.angular);
    }
}

static void updateControlOutputs(uint32_t now) {
    if (!input.connected || !areMotorsReady() || !auxOutputsReady) {
        if (controlArmed) shutdownOutputs();
        return;
    }

    // Check the old report time first. A report after a gap must re-arm.
    if (controlArmed && now - lastReportMs >= kControllerTimeoutMs) {
        shutdownOutputs();
    }
    if (input.freshReport) lastReportMs = now;

    if (!controlArmed) {
        if (!input.freshReport || !isMovementNeutral(input)) return;
        const Intent neutral = mapInputToIntent(input);
        controlArmed = !neutral.stop && !neutral.pulseAction &&
                       !neutral.toggleAction && !neutral.holdAction;
        return; // Keep outputs inactive on the arming tick.
    }

    currentIntent = mapInputToIntent(input);
    outputControl(now);
}

void update() {
    input = readInput();
    updateControlOutputs(millis());
    logInputs();

    static int debugCounter = 0;
    debugCounter++;

    if (intentLoggingEnabled && debugCounter % 50 == 0) {
        logf(INFO, "Intent L: %.2f A: %.2f Conn: %d", currentIntent.linear,
             currentIntent.angular, input.connected);
    }
}

void setInputSnapshotLoggingEnabled(bool enabled) {
    inputSnapshotLoggingEnabled = enabled;
    logf(INFO, "Input snapshot logging: %s", enabled ? "ON" : "OFF");
}

bool isInputSnapshotLoggingEnabled() {
    return inputSnapshotLoggingEnabled;
}

void setButtonChangeLoggingEnabled(bool enabled) {
    buttonChangeLoggingEnabled = enabled;
    logf(INFO, "Button change logging: %s", enabled ? "ON" : "OFF");
}

bool isButtonChangeLoggingEnabled() {
    return buttonChangeLoggingEnabled;
}

void setIntentLoggingEnabled(bool enabled) {
    intentLoggingEnabled = enabled;
    logf(INFO, "Intent logging: %s", enabled ? "ON" : "OFF");
}

bool isIntentLoggingEnabled() {
    return intentLoggingEnabled;
}

void setBatteryLoggingEnabled(bool enabled) {
    batteryLoggingEnabled = enabled;
    logf(INFO, "Battery in input logs: %s", enabled ? "ON" : "OFF");
}

bool isBatteryLoggingEnabled() {
    return batteryLoggingEnabled;
}
