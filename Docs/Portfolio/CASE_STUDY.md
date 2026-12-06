# Building a Configurable Bluetooth Drivetrain Controller on ESP32

## Engineering problem

A small two-motor robot needs to turn a gamepad input into predictable commands for a physical drivetrain. Robo-8000 explored how to keep Bluetooth protocol details and controller layouts out of the motor code, while making control bindings and motor polarity editable on the device. The ESP32 needed to handle input, drive outputs, local configuration, and diagnostics within one firmware image. [Architecture overview](../Architecture/Overview.md)

![Close-up of a Robo-8000 gearmotor, bracket and wheel](Images/robo-8000-drivetrain.jpg)

*A gearmotor, wheel and mounting bracket from the supplied drivetrain photo.*

## Implementation and trade-offs

**Translate input once.** The Bluepad32 adapter converts controller-specific values to a normalized `RawInput`. The mapper reads axis and button names from JSON and produces a typed `Intent` with linear movement, steering, stop, and auxiliary actions. Deadzone filtering suppresses small stick movements and exponential smoothing softens changes at the cost of response lag. Firmware outside the adapter works with common input fields and does not call a controller-specific API. [Input adapter](../../src/input/GamepadManager.cpp) · [Mapping](../../src/mapping/mapping.cpp) · [Intent type](../../src/system/types.h)

**Drive both sides from one movement command.** Arcade drive uses `left = linear + angular` and `right = linear - angular`. When either magnitude exceeds one, dividing both by the larger magnitude keeps the left-to-right ratio. For example, a linear command of 0.8 and steering of 0.6 give raw commands of 1.4 and 0.2, which scale to 1 and about 0.143. The motor layer converts these values to signed duty and applies independent motor inversion for mirrored installations. ESP32 LEDC supplies hardware PWM, with a 20 kHz, 8-bit configuration. The documented DRV8833 is the H-bridge interface. The controller commands duty and has no wheel-speed feedback. [Motor implementation](../../src/motor/motor.cpp) · [Hardware inventory](../Hardware/Overview.md)

**Keep settings on the device.** A small embedded web form edits network settings and mapping JSON over a local Wi-Fi AP. ESP32 Preferences stores the values in NVS, allowing bindings and polarity changes without editing the sketch. Applying the mapping at boot keeps activation predictable and requires a reboot after changes. The lightweight web interface has an open AP and uses unauthenticated HTTP. Serial diagnostics report normalized input, intent, configuration, and reset reason, which makes it possible to inspect each stage before connecting motor power. [Configuration](../Firmware/Configuration.md) · [Diagnostics](../Firmware/Diagnostics.md)

<img src="Images/robo-8000-battery-motorDriver.jpg" alt="Close-up of the photographed battery pack, motor driver board and chassis wiring" width="480">

*The photographed assembly shows a battery pack and motor driver board. The wiring, operating voltage and protection of the assembly remain unverified.*

## Safety review and targeted remediation

The review traced RUN → CONFIG from the mode switch and serial command to the motor outputs. In the earlier revision, leaving RUN suspended control updates while the last LEDC duty could remain active. The same gap could leave an auxiliary output asserted. The targeted change made mode transitions invoke one shutdown routine before their blocking Wi-Fi operations. The routine commands coast, clears the auxiliary outputs, and resets intent and filter history. Startup now initializes motor PWM early and gates drive on the initialization result. [Early firmware revision](https://github.com/rhyshorner/robo-8000/tree/07cf4f2) · [Remediation commit](https://github.com/rhyshorner/robo-8000/commit/68792e7)

The review also separated Bluetooth connection status from control authority. A selected controller retains ownership, and a second connected pad cannot inherit it automatically. Startup, reconnects, mode changes, and timeout recovery require a fresh neutral report. The watchdog uses report freshness exposed by the selected Bluepad32 controller. A held stick may produce identical values in independently received reports. The change also rejects unsafe GPIO mappings, omits saved passwords from HTML and serial diagnostics, and removes the dormant telemetry startup path. [Controller selection](../../src/input/GamepadManager.cpp) · [Control shutdown and re-arm](../../src/control/control.cpp) · [Configuration validation](../Firmware/Configuration.md)

## Results and verification boundaries

Source review establishes the implementation paths. Phase 1.1 host checks exercised shutdown, re-arming, rollover, and LEDC initialization handling with mocks. The earlier roadmap records a CONFIG → RUN crash on a build logging Bluepad32 v4.1.0. Its status on the current revision is open. This revision has no verified fresh ESP32 compile, measured response time, or physical drivetrain validation. Software shutdown commands motor coast and physical power isolation requires separate hardware. [Verification record](VERIFICATION.md)

## Lessons learned

- A scheduler gate and a hardware output have different lifetimes. A mode transition must actively command the intended electrical state.
- Controller connection, receipt of a new report, and permission to move are separate concerns. Neutral re-arming gives reconnect and mode changes a predictable starting point.
- A typed boundary makes mapping and drive math easier to inspect. Output pin validation and build evidence matter just as much when the firmware crosses into hardware.
- Source inspection, mock tests, and a logic-analyser trace support different claims. Keeping those records distinct makes the project easier to reproduce and review.
