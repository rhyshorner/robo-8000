// src/tobo-8000.ino
#include <Arduino.h>

#include "src/control/control.h"
#include "src/input/input.h"
#include "src/system/loop.h"
#include "src/system/serial_commands.h"
#include "src/utils/log.h"
#include "src/utils/loop_profiler.h"
#include "src/config/preferences_storage.h"
#include "src/motor/motor.h"

void setup() {
    const bool motorsReady = initMotors();
    Serial.begin(115200);

    esp_reset_reason_t reason = esp_reset_reason();
    logf(INFO, "Reset reason: %d", reason);
    
    log(INFO, "System starting");
    if (!motorsReady) log(ERROR, "Motor PWM initialization failed; drive disabled");

    initPreferencesStorage(); 

    initControl();
    initLoop();
    initSerialCommands();
}

void loop() {
    //beginLoopProfile();

    updateLoop();
    updateSerialCommands();

    //endLoopProfile();
}
