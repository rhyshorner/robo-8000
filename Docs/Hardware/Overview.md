# Hardware overview

The source fixes the electrical signal assignments. The inventory below records the hardware named in project materials and the gaps in the as-built record.

| Item | Evidence |
| --- | --- |
| ESP32 development board | The Arduino sketch targets ESP32. The classic ESP32 pin policy and generic board image indicate the intended board family. The exact module, board revision, and USB-to-serial bridge are unconfirmed. |
| Dual H-bridge | Project notes name **DRV8833** as current and **MX1616H** as previous. Firmware uses two logic inputs per motor. Exact module part number and historical wiring are unverified. |
| Brushed gearmotors | Project notes list **6 V N20-style micro gearmotors** at approximately **500 RPM**. Manufacturer, part number, stall current, gearbox ratio, and speed test conditions are unknown. |
| Mode switch and indicator | Firmware configures an active-low pulled-up switch and an active-high RUN indicator. The physical parts and wiring remain unconfirmed. |
| Chassis, wheels, and power system | Supplied photos show the chassis, wheels, motor mounting, and power components. The repository has no as-built BOM, chassis drawings, CAD, or verified wiring diagram. |

[Firmware pin constants](../../src/config/hardware_pins.h) · [Inventory in the Phase 1.1 README](https://github.com/rhyshorner/robo-8000/blob/68792e7/README.md#motor) · [Historical roadmap](../../src/docs/roadmap.md)

## GPIO assignments

| Signal | GPIO | Assignment |
| --- | --- | --- |
| Left motor IN1 / IN2 | 18 / 19 | Fixed, PWM outputs |
| Right motor IN1 / IN2 | 21 / 22 | Fixed, PWM outputs |
| Mode switch | 33 | Fixed, input pull-up. HIGH selects RUN and LOW selects CONFIG. |
| Mode indicator | 2 | Fixed, HIGH in RUN |
| Pulse / toggle / hold | 25 / 4 / 5 | Bundled defaults, assignable through the mapping |

The firmware allows action outputs on GPIO 4, 5, 13, 14, 23, 25, 26, 27, and 32. Assignments must be distinct and avoid motor and mode pins. GPIO 2 and GPIO 5 are boot strapping pins on the classic ESP32. GPIO 5 is retained as the hold default, so review the attached load and board reset behaviour. [GPIO policy](../../src/config/hardware_pins.h) · [Espressif strapping-pin guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/schematic-checklist.html)

## Differential drive and PWM

Arcade drive starts with `left = linear + angular` and `right = linear - angular`. If either magnitude exceeds one, both values are divided by the greatest magnitude. This preserves their ratio before scaling to ±255. Per-side inversion changes the sign for the selected motor. Duty represents open-loop drive demand. The firmware has no wheel-speed feedback.

| Command | IN1 | IN2 |
| --- | --- | --- |
| Positive | PWM | LOW |
| Negative | LOW | PWM |
| Zero / coast | LOW | LOW |
| Brake helper | Requests duty 255 | Requests duty 255 |

LEDC is configured for **20 kHz, 8-bit PWM**. The brake helper has no application caller. DRV8833 braking requires both inputs high, and the helper's actual signal levels depend on the selected LEDC core and need bench verification. Mode changes, loss of authority, and the default stop button use coast. [Motor implementation](../../src/motor/motor.cpp) · [DRV8833 datasheet](https://www.ti.com/lit/ds/symlink/drv8833.pdf) · [Espressif LEDC duty conventions](https://docs.espressif.com/projects/arduino-esp32/en/latest/migration_guides/3.x_to_4.0.html#ledc)

## Power and as-built evidence

There is no verified battery, supply voltage, or protective device specification for the assembled platform. The DRV8833 IC's 2.7–10.8 V operating range describes the IC. Confirm the breakout, motor voltage and stall current, regulation, current limit, thermal headroom, and protection separately. Separate logic and motor supplies need a common signal ground. Treat the GPIO table as firmware evidence and confirm the actual module pin labels before making connections. Physically isolate motor power during handling and configuration. [TI product information](https://www.ti.com/product/DRV8833)

The [tracked ESP32 pinout JPEG](../../src/docs/esp32-pinoput.jpeg) is a generic reference of unverified provenance. The [visual checklist](../Portfolio/VISUAL_CHECKLIST.md) records the supplied photos and image attribution gaps.
