# robo-8000  
esp32 / bluepad32 / arduino project

---

## Arduino IDE setup

- add urls to additional board manager  
  - https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json  
  - https://raw.githubusercontent.com/ricardoquesada/esp32-arduino-lib-builder/master/bluepad32_files/package_esp32_bluepad32_index.json  
- install library **ArduinoJson by Benoit Blanchon**  
- install board manager **esp32_bluepad32 by Ricardo Quesada**

---

## Windows COM PORT driver

- install CP210x driver  
  https://www.silabs.com/documents/public/software/CP210x_Universal_Windows_Driver.zip  

---

## System overview

```
Gamepad → Input → Mapping → Intent → Control → Motor / GPIO outputs
```

- **CONFIG mode** → The firmware commands zero motor PWM and clears the auxiliary outputs before starting the Wi-Fi configuration server.
- **RUN mode** → The firmware accepts drive commands after a fresh neutral report from the selected controller.

Join the open `Robo8000Config` access point and open the address shown on
serial, typically `192.168.4.1`. The HTTP form has no authentication or
encryption. Use a controlled bench and avoid submitting real credentials over
this AP. The form and `show_config` omit the saved Wi-Fi password. Leave the
password field blank to keep it. Mapping changes take effect after reboot.

---

## Mode switch + indicator LED

| Pin | Function |
|-----|--------|
| GPIO 33 | Mode switch (INPUT_PULLUP) |
| GPIO 2  | Mode LED |

- **Switch HIGH → RUN mode**
- **Switch LOW → CONFIG mode**
- LED **ON = RUN**, **OFF = CONFIG**

---

## Motor

- Type: DC micro gearmotor (N20)
- Voltage: 6V
- Speed: ~500 RPM

---

## Motor driver

- Current: **DRV8833**
- Previous: ~~MX1616H~~

### Motor pinout (ESP32 → driver)

| Motor | IN1 | IN2 |
|------|-----|-----|
| LEFT | GPIO 18 | GPIO 19 |
| RIGHT | GPIO 21 | GPIO 22 |

### Behaviour

| IN1 | IN2 | Result |
|-----|-----|--------|
| PWM | LOW | Forward |
| LOW | PWM | Reverse |
| LOW | LOW | Coast |
| HIGH | HIGH | Brake |

- PWM: 20kHz, 8-bit (0–255)

---

## Motor control API

```cpp
setMotor(LEFT, 100);     // forward
setMotor(RIGHT, -100);   // reverse

setTank(100, 100);       // both forward
setArcade(linear, angular); // main drive method

stopMotors();            // coast
brakeMotors();           // brake helper, unused by the controller stop path
```

- Speed range: **-255 → +255**

---

## GPIO outputs (mapping-driven)

From mapping config:

| Function | Pin | Behaviour |
|----------|-----|----------|
| pulse | GPIO 25 | momentary HIGH |
| toggle | GPIO 4 | toggles on press |
| hold | GPIO 5 | follows button |

- Pulse duration configurable (default 120ms)
- Configurable action pins on the classic ESP32 are GPIO 4, 5, 13, 14, 23, 25,
  26, 27 and 32. Assign distinct pins. Invalid saves are rejected and invalid
  stored mappings fall back to the bundled defaults. GPIO 5 is retained for the
  existing hold wiring and is a boot strapping pin. Verify the attached load
  allows the board to boot.

---

## Controller mapping (default)

- Left stick Y → forward/back
- Left stick X → turning
- RB → sets the boost flag, with no effect on motor duty
- B → coast both motors while held
- Y → pulse
- X → toggle
- A → hold

---

## Serial commands

| Command | Description |
|--------|------------|
| `mode run` | Switch to RUN mode and wait for a fresh neutral gamepad report |
| `mode config` | Shut down drive and auxiliary commands and start the Wi-Fi config server |
| `mode toggle` | Toggle between RUN and CONFIG |
| `mode` | Print current mode |
| `heartbeat on/off` | Enable/disable loop heartbeat logging |
| `input on/off` | Enable periodic input state logging |
| `buttons on/off` | Log button press changes |
| `intent on/off` | Log processed movement intent |
| `battery_log on/off` | Include the controller battery reading in input logs |

---

## Loop timing

- The control loop targets **50 Hz (20 ms)**.

---

## Safety behaviour

- Motor PWM starts at zero. A reported PWM initialization failure disables drive.
- The software shuts down motor and auxiliary outputs on detected loss of the
  controlling gamepad or after 500 ms without a report from it, checked on the
  next RUN update. A controller that reports infrequently may time out even
  while connected.
- A second gamepad cannot take over while the current one is in control.
  If the owner disconnects with other Bluetooth input devices still connected,
  disconnect them all or cycle CONFIG → RUN with only the intended gamepad connected.
- Startup, reconnect, return to RUN, and timeout recovery require a fresh
  report with both mapped movement controls neutral and stop and auxiliary
  buttons released.
- Holding the default **B** button commands coast and clears movement filter
  history. The auxiliary actions remain independent. Drive can resume on
  release if movement input is held.
- Software shutdown depends on the running firmware and commands coast.
  Physically isolate motor power when configuring or handling the robot.
  Verify reset, mode-transition, timeout and controller behaviour with motor
  power isolated before attempting a powered demonstration.

---

## Power notes

- The project notes identify 6 V motors. Confirm the actual motor and driver
  module ratings, stall current, regulator and protection before applying power.
- Any separate logic and motor supplies need a common ground for the driver
  control signals. The motor supply and battery arrangement remain unverified.

---

## Known quirks

- MX1616H may not like PWM on both pins (DRV8833 preferred)
- GPIO 2 is reserved for the mode indicator.
- Telemetry is disabled. The firmware starts no network telemetry worker and
  sends no controller telemetry.

---

## Next planned improvements

- acceleration limiting
- current limiting / brownout protection
- per-motor calibration
- telemetry streaming
