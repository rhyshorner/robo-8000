# Architecture overview

Robo-8000 is an Arduino C++ sketch with a control pipeline for a two-motor drivetrain and a separate configuration path. The [README diagram](../../README.md#firmware-architecture) shows the main data flow. The [historical roadmap](../../src/docs/roadmap.md) records earlier plans and observations.

## Startup and scheduling

`setup()` initializes the four motor inputs and LEDC PWM first, with zero duty. It starts serial, logs the reset reason, loads Preferences and the boot mapping, initializes the auxiliary pins inactive, and starts the initial mode services. A reported PWM initialization failure leaves drive disabled. Older Arduino-ESP32 LEDC APIs report timer setup success through the returned frequency. The legacy pin attachment call has no result. The newer branch checks attachment and the initial zero-duty write. [Sketch entry point](../../robo-8000.ino) · [Motor implementation](../../src/motor/motor.cpp)

`loop()` services the mode manager and RUN control through a `millis()` scheduler, then handles serial commands on each outer loop pass. The scheduler targets one control update every 20 ms. When more than two intervals behind, it resets the cadence to the current time. Transitional Wi-Fi delays and serial or web servicing can affect timing. [Scheduler](../../src/system/loop.cpp) · [Mode manager](../../src/system/mode_manager.cpp)

## Controller to output

| Stage | Responsibility |
| --- | --- |
| [Bluetooth adapter](../../src/input/GamepadManager.cpp) | Registers Bluepad32 callbacks, disables virtual devices, polls `BP32.update()`, and selects a gamepad. Stick values are divided by 512 and clamped to ±1, with the Y axes negated. Triggers are divided by 1023 and clamped to 0–1. |
| [Raw input](../../src/input/input.h) | Carries axes, triggers, buttons, connection state, and freshness outside the Bluepad32 interface. The adapter uses `hasData()` for the selected controller. An identical value in two reports still represents two reports. |
| [Control authority](../../src/control/control.cpp) | Requires successful output initialization and a fresh neutral report after startup, a disconnect, return to RUN, or timeout. An active gamepad retains ownership while it is eligible. |
| [Mapping](../../src/mapping/mapping.cpp) | Resolves configured controls, applies axis inversion and a hard deadzone, then applies exponential smoothing to movement. Produces the [typed intent](../../src/system/types.h) carrying movement, stop, boost flag, and auxiliary actions. |
| [Control outputs](../../src/control/control.cpp) | Detects rising edges for pulse and toggle, mirrors the hold button, and selects motor coast or arcade drive. |
| [Motor output](../../src/motor/motor.cpp) | Mixes left and right duties, applies per-side polarity, and writes LEDC. See the [drive calculation and input states](../Hardware/Overview.md#differential-drive-and-pwm). |

The input data type keeps the mapper and motor layer independent of controller models. Bluepad32 supplies the Bluetooth protocol and gamepad support. The project has no verified model-by-model compatibility matrix. Controller model, firmware, protocol, and ESP32 variant affect pairing support. [Bluepad32 supported gamepads](https://retro.moe/bluepad32/supported_gamepads/)

## Modes and shutdown

| Mode | Behaviour |
| --- | --- |
| **CONFIG** | Runs the Wi-Fi access point and web form. The scheduler skips RUN control. Bluetooth initializes on first entry to RUN and can remain initialized after returning to CONFIG. |
| **RUN** | Stops the configuration AP and server, attempts station Wi-Fi if configured, and polls Bluetooth during control updates. The drive path does not depend on station Wi-Fi connecting. |

The switch is debounced for 200 ms after startup. Serial mode commands can override it until the next debounced switch change. Both transition paths invoke the same shutdown before delays or network operations. Shutdown commands zero PWM, drives all configured action outputs low, cancels pulse and toggle state, clears intent and smoothing, and disarms control. [Mode transitions](../../src/system/mode_manager.cpp) · [Output shutdown](../../src/control/control.cpp)

When the owner disconnects, an already-connected device cannot automatically inherit control. To change controllers, disconnect all input devices or cycle CONFIG → RUN with only the intended gamepad connected. The RUN entry discards buffered input. A subsequent fresh report must show neutral mapped axes with stop and action buttons released. A 500 ms interval without an owner report also disarms control on the next RUN update. The timeout depends on the loop running and Bluepad32 surfacing reports and connection changes. [Controller selection](../../src/input/GamepadManager.cpp) · [Verification boundaries](../Portfolio/VERIFICATION.md)

Holding the mapped stop button commands coast and clears smoothing. Auxiliary actions continue independently and drive can resume on release if movement input is held. Loss of authority and mode changes use the full output shutdown. Both paths command software-controlled coast. Physical power isolation is a separate hardware measure.
