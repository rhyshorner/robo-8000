# Robo-8000

Robo-8000 is a historical ESP32 prototype for driving a two-motor robot from a Bluetooth gamepad. It translates controller input into movement commands, drives a differential drivetrain using hardware PWM, and hosts a small Wi-Fi page for editing settings.

## Getting started

Read the [plain-English user manual](Docs/UserGuide/USER_MANUAL.md) to identify the parts, open the settings page, pair a gamepad and look up the default controls. It covers an already-flashed unit with motor power isolated.

- Explore the [firmware architecture](Docs/Architecture/Overview.md) or [hardware overview](Docs/Hardware/Overview.md).
- Read the [engineering case study](Docs/Portfolio/CASE_STUDY.md) for the design decisions and safety review.
- Check the [verification record](Docs/Portfolio/VERIFICATION.md) and [known limitations](#safety-behaviour-and-limitations) before planning a demonstration.

<img src="Docs/Portfolio/Images/robo-8000.jpg" alt="Three-quarter view of the assembled Robo-8000 prototype with visible chassis wiring and wheels" width="720">

## Project status

The original engineering goal was to change controller bindings and motor polarity without rewriting the drive code. The firmware implements normalized gamepad input, JSON mappings, two-channel motor control, pulse, toggle and hold GPIO actions, persistent settings, and serial diagnostics. A later review addressed output shutdown, controller ownership, and restart behaviour. Firmware development is closed for this portfolio revamp. [Engineering case study](Docs/Portfolio/CASE_STUDY.md)

The implementation has been reviewed against source, with selected logic exercised by host-side tests and mocks. A fresh ESP32 build and physical operation of this revision remain unverified. [Verification record](Docs/Portfolio/VERIFICATION.md)

## Technology stack

- **Firmware** — Arduino C++ on ESP32, using the Arduino-ESP32 core and ESP32 LEDC hardware PWM.
- **Controller** — Bluepad32 with BTstack, exposed to the application through a normalized input adapter.
- **Configuration and diagnostics** — ArduinoJson, ESP32 Preferences backed by NVS, and firmware-generated HTML and CSS served by the Arduino Wi-Fi and WebServer libraries. Serial runs at 115200 baud.

## Firmware architecture

```mermaid
flowchart TD
    Pad["Bluetooth gamepad"] --> Adapter["Bluepad32 and GamepadManager"]
    Adapter --> Input["RawInput and report freshness"]
    Input --> Authority["Controller ownership and neutral re-arm"]
    Authority --> Mapping["JSON-driven mapping"]
    Mapping --> Intent["Typed Intent"]
    Intent --> Control["Drive and auxiliary control"]
    Control --> Motors["Differential mixing and LEDC PWM"]
    Control --> Aux["Pulse, toggle, and hold GPIO"]
    Switch["Mode switch and serial commands"] --> Mode["Mode manager"]
    Mode -->|Schedules RUN control| Authority
    Mode -->|Shuts down outputs before transitions| Control
    Mode -->|Starts in CONFIG| Web["Embedded configuration form"]
    Web -->|Saves settings| NVS["ESP32 Preferences and NVS"]
    NVS -->|Loads mapping at boot| Mapping
```

The adapter normalizes sticks and triggers and exposes a common set of buttons. Mapping converts this input to a typed `Intent` after optional axis inversion, deadzone filtering, and smoothing. The default left stick controls forward and reverse on Y and steering on X. B requests coast while held. Y, X, and A drive pulse, toggle, and hold outputs. RB sets a boost flag with no effect on motor duty. [Architecture overview](Docs/Architecture/Overview.md) · [Mapping reference](Docs/Firmware/Configuration.md#mapping-json)

For differential drive, the firmware adds steering to the left command and subtracts it from the right. It scales both commands together when either exceeds full scale, then converts them to signed PWM duties. Each motor can be reversed independently in configuration. A zero command drives both inputs low for coast. [Motor implementation](src/motor/motor.cpp)

## Hardware

The firmware targets a classic ESP32 development board. The project records name a **DRV8833** dual H-bridge and **6 V N20-style brushed gearmotors**, listed at approximately 500 RPM. The exact installed board, module, motors, wiring, and power system remain unverified. [Hardware overview](Docs/Hardware/Overview.md)

| Firmware connection | ESP32 GPIO |
| --- | --- |
| Left motor IN1 / IN2 | 18 / 19 |
| Right motor IN1 / IN2 | 21 / 22 |
| Mode switch | 33 with pull-up, LOW selects CONFIG |
| RUN indicator | 2, active HIGH |
| Pulse / toggle / hold | 25 / 4 / 5 by default, configurable |

## Build and configure

1. Keep [robo-8000.ino](robo-8000.ino) and `src/` in a folder named `robo-8000` so Arduino can compile the sources recursively.
2. Follow the [Bluepad32 Arduino setup](https://retro.moe/bluepad32/plat_arduino/) to add the Espressif and Bluepad32 Boards Manager indexes and install `esp32` and `esp32_bluepad32`. Select the matching classic ESP32 board under **ESP32 + Bluepad32 Arduino**.
3. Install **ArduinoJson by Benoît Blanchon** from Library Manager. Open the sketch and use **Verify**. The repository has no known-good FQBN, pinned dependency set, or fresh-clone compile record for this revision.
4. On an already-flashed bench unit, **isolate motor power before configuration**. Select CONFIG, join `Robo8000Config`, and open the address printed on serial, typically `http://192.168.4.1/`. The form saves settings to NVS. Leave the password field blank to preserve the existing value. Reboot to apply mapping, action-pin, filter, or motor inversion changes.

The CONFIG access point is open and the form uses unauthenticated HTTP. Use sample credentials on a controlled bench. [Configuration workflow](Docs/Firmware/Configuration.md) · [Serial diagnostics](Docs/Firmware/Diagnostics.md)

## Safety behaviour and limitations

- The firmware commands zero motor PWM and clears auxiliary outputs before mode-transition delays and when controller authority is lost. The active controller keeps ownership, and starting or resuming control requires a fresh neutral report with stop and auxiliary buttons released.
- The control interval targets **20 ms (50 Hz)**. LEDC is configured for **20 kHz at 8-bit resolution**. The report timeout is **500 ms**, checked on a RUN update. These are configured values. Measured timing and stopping behaviour remain unverified.
- **Software shutdown commands motor coast. Physical motor-power isolation requires a separate means.** Reset pin levels, power integrity, and driver behaviour need physical verification before any powered demonstration.
- Drive is open loop, with no encoder feedback or acceleration limiting. The repository has no verified controller compatibility matrix, as-built schematic, approved motor supply specification, or production qualification. Boost has no motor effect and telemetry is disabled.

## Documentation

| Document | Coverage |
| --- | --- |
| [User manual](Docs/UserGuide/USER_MANUAL.md) | Plain-English setup, controller controls, troubleshooting, and quick reference |
| [Architecture](Docs/Architecture/Overview.md) | Control pipeline, scheduling, modes, and output shutdown |
| [Hardware](Docs/Hardware/Overview.md) | Inventory, pin assignments, PWM, and power limitations |
| [Configuration](Docs/Firmware/Configuration.md) | Embedded web form, NVS, schema, and validation |
| [Diagnostics](Docs/Firmware/Diagnostics.md) | Serial commands, logging, and profiler status |
| [Engineering case study](Docs/Portfolio/CASE_STUDY.md) | Design decisions, safety review, and lessons |
| [Visual checklist](Docs/Portfolio/VISUAL_CHECKLIST.md) | Original hardware photos, screenshots, and diagrams to add when available |
| [Verification](Docs/Portfolio/VERIFICATION.md) | Source findings, host results, historical observations, and open checks |
| [Historical roadmap](src/docs/roadmap.md) | Original development plans and observations |

## Licensing and asset provenance

The original Robo-8000 code and associated documentation are available under the [MIT licence](LICENSE), copyright 2026 Rhys Horner. The six supplied photographs are credited to rights holder Rhys Horner and used by permission in this repository and professional portfolio. Photographs are excluded from the MIT grant. [Photo attribution and placements](Docs/Portfolio/VISUAL_CHECKLIST.md#photo-attribution)

Third-party dependencies retain their own terms. Bluepad32 is published under Apache 2.0, ArduinoJson under MIT, and Arduino-ESP32 under LGPL 2.1 with component-specific notices. BTstack has separate terms, including licensing considerations for closed-source ESP32 use. Confirm the exact packages and applicable notices before distributing binaries. [Bluepad32](https://github.com/ricardoquesada/bluepad32#license) · [BTstack](https://github.com/bluekitchen/btstack/blob/master/LICENSE) · [ArduinoJson](https://arduinojson.org/) · [Arduino-ESP32](https://github.com/espressif/arduino-esp32/blob/master/LICENSE.md)
