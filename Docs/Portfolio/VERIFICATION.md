# Verification record

This record describes the firmware at the Phase 1.1 remediation baseline, [`68792e7`](https://github.com/rhyshorner/robo-8000/commit/68792e7). Phase 2 documents that revision.

## Evidence by type

| Evidence | Established | Open |
| --- | --- | --- |
| **Source review** | Bluetooth input normalization, JSON mapping, typed intent, differential mixing, LEDC configuration, Preferences storage, web form, serial diagnostics, centralized shutdown, ownership, and fresh neutral re-arm. | Device timing, controller-specific report cadence, electrical outputs, and physical motion. |
| **Documented hardware** | Project records name a DRV8833, 6 V N20-style gearmotors, and an approximate 500 RPM rating. The source defines GPIO assignments. | Exact installed board, motor and driver part numbers, wiring, power design, chassis, and physical cutoff. |
| **Supplied photographs** | Photos show the assembled chassis, a motor and wheel mounting, electronics and a gamepad. | The photos do not establish electrical wiring, operating behaviour, component ratings or gamepad compatibility. [Image record](VISUAL_CHECKLIST.md) |
| **Host-side regression checks** | Phase 1.1 passed the [GPIO policy test](../../tests/gpio_policy.cpp) and temporary C++ tests using Arduino, Bluepad32, LEDC, and web mocks. | ESP32 toolchain compatibility, library behaviour on the target, actual NVS writes and radio behaviour. |
| **Historical runtime observation** | The [roadmap](../../src/docs/roadmap.md) records a CONFIG → RUN exception and reboot on a build reporting Bluepad32 v4.1.0. | Reproduction or closure of the crash on the documented revision. The historical record does not pin the current build environment. |
| **ESP32 compilation** | The normal build entry point is the Arduino sketch. Source retains two LEDC API branches. | Fresh-clone compile, exact board FQBN and menu settings, and repeatable package versions. Phase 1.1 found no installed ESP32 Arduino toolchain in its environment. |
| **Physical hardware behaviour** | The shutdown path commands zero PWM and clears auxiliary states. For the documented driver, the intended zero-input state is coast. | Reset and boot levels, measured PWM and timeout behaviour, Bluetooth loss and reconnect, mechanical coast, electrical faults, and physical power isolation. |
| **Deferred or disabled** | RB populates a boost flag. Telemetry code is retained historically with no active worker or producer. | Motor boost, active telemetry, acceleration limiting, measured motor calibration, and other roadmap ideas. |

## What the host checks covered

- The retained `tests/gpio_policy.cpp` checks valid assignments, reserved and unsuitable pins, out-of-range values, and duplicate assignments.
- Temporary Phase 1.1 control and motor harnesses exercised legacy and newer LEDC branches with mocks, including initialization failure and cleanup, output shutdown before mode delays, auxiliary state cancellation, disconnect and controller selection, neutral re-arming, repeated fresh reports, and unsigned timer rollover.
- A temporary web harness exercised saved-password omission, blank-field preservation, password replacement, and rejection of invalid submissions without an NVS write call. NVS itself was outside the host check.

The temporary harnesses are described here as recorded results. The standalone GPIO policy check is the only one of these checks tracked in the repository. It also passed when rerun with the existing Windows C++ compiler during Phase 2.

## Configured timing

| Setting | Source value | Interpretation |
| --- | --- | --- |
| RUN control update | 20 ms nominal interval, or 50 Hz | A cooperative scheduler target. Timing varies with work in the loop. |
| Motor PWM | 20 kHz, 8-bit | LEDC configuration. Actual output waveforms remain unmeasured. |
| Controller report timeout | 500 ms | Checked during RUN using the selected controller's report freshness. The last software output can persist if the loop stalls, and mechanical stopping time depends on the drivetrain. |

[Scheduler](../../src/system/loop.cpp) · [PWM constants](../../src/config/hardware_pins.h) · [Timeout handling](../../src/control/control.cpp)

## Checks before any powered demonstration

These checks remain open and are outside the documentation phase.

1. Identify the board, motor driver module, motors, and power arrangement. Capture a clean ESP32 verify result with the exact board profile, dependency versions, and firmware revision.
2. With motor power isolated, inspect startup and reset levels and check both mode transitions via GPIO and serial. Verify zero motor PWM and low auxiliary outputs on disconnect, timeout, and CONFIG entry.
3. Use the intended gamepad to check repeated reports from a held control, radio loss, reconnect, controller ownership, and neutral re-arm. Compare configured timeouts with logic-analyser timestamps before making timing claims.
4. Confirm the power design and physical isolation before applying motor power. Software shutdown commands coast. Mechanical stopping and power interruption require independent evidence.
