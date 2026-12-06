# Robo-8000 user manual

Robo-8000 is an experimental robot prototype. A handheld Bluetooth controller, also called a gamepad, sends driving commands to the robot. A separate settings page lets you change how the controls work. You open that page on a phone or computer.

This guide assumes the robot already has its firmware installed. The instructions describe what the code is designed to do. An ESP32 build of this revision and its physical behaviour remain unverified. Keep motor power physically disconnected while following this guide. See the [checks required before powered use](../Portfolio/VERIFICATION.md#checks-before-any-powered-demonstration).

- [Set up the robot and open its settings page](#connect-to-the-settings-page)
- [Connect a controller](#connect-a-bluetooth-controller)
- [Look up or change the controls](#default-controller-layout)
- [Find help](#troubleshooting) or use the [quick reference](#quick-reference)

## What you need

- An assembled Robo-8000 with the software already loaded.
- A phone or computer with Wi-Fi and a web browser.
- A Bluetooth gamepad. Check the pairing instructions for its exact model.
- A way to power the controller board while keeping the motors physically disconnected from their power source. Have someone familiar with the robot identify the correct connections first.
- A USB data cable that fits the board if you plan to look at diagnostic messages.

The phone or computer opens the settings page. The gamepad connects directly to the robot by Bluetooth. The settings page does not steer the robot.

```mermaid
flowchart TD
    Pad["Gamepad sends button and stick commands"] --> Robot["Robo-8000"]
    Browser["Phone or computer edits settings over Wi-Fi"] --> Robot
    Robot --> Drive["Motor driver controls the wheels"]
```

## Get to know Robo-8000

![Top view of Robo-8000 showing four wheels, the controller board, the battery and wiring](../Portfolio/Images/robo-8000-overview.jpg)

*Figure 1. Top view of the supplied assembly. The controller board, wiring and battery are visible. Use the table to learn each part’s role. Ask the owner to identify the switch, indicator and motor-power connection on your unit.*

| Part | What it does |
| --- | --- |
| ESP32 controller board | The small computer on the robot. It receives gamepad input and runs the settings page. |
| Motor driver | The board that takes commands from the ESP32 and controls power to the motors. |
| Motors and wheels | The motors turn the wheels. Driving the two sides differently steers the robot. |
| Bluetooth gamepad | The handheld controller. Its sticks and buttons send commands to the robot. |
| Mode switch | Chooses between driving mode and settings mode. Identify the marked positions on your unit before using it. |
| Status indicator | The firmware switches its indicator output on in RUN and off in CONFIG. The light shows mode. An illuminated RUN light does not confirm that driving is enabled. |
| USB connection | Connects the board to a computer for diagnostic messages. Use a data cable. Confirm how your board is powered before connecting it. |
| Power supply | Provides power for the electronics and motors. Confirm the actual supply and which connection isolates motor power before use. |

![Close-up of the ESP32 board and nearby power electronics](../Portfolio/Images/robo-8000-esp32-powerSupply.jpg)

*Figure 2. The ESP32 board and nearby power electronics. The board’s USB connector faces left in this photo. A labelled photo of the physical mode switch and status indicator can be added once their locations are confirmed.*

## Choose a mode

| Mode | Use it for | Status indicator |
| --- | --- | --- |
| **CONFIG** | Opening the robot’s Wi-Fi settings page. The firmware pauses driving and extra outputs. | Off |
| **RUN** | Connecting a gamepad and reading driving commands once the controller is ready. | On |

1. Keep motor power physically disconnected. Leave the controller board powered.
2. Move the physical switch to the confirmed **CONFIG** or **RUN** position. The switch is read at startup. A change while running is accepted after the switch settles.
3. Check the indicator. Use the [serial mode check](#optional-usb-diagnostics) if the indicator is missing or unclear.

Before changing modes, the software tells the motors to coast and switches off any extra outputs, including a timed pulse or a latched toggle. Coasting lets the wheels roll until they slow down. **CONFIG does not disconnect motor power.** Use the identified physical isolation point whenever you configure or handle the robot.

When entering RUN, the robot waits for a new report with the mapped movement controls at rest and stop and action buttons released. This is called *neutral*. It helps prevent movement from a stick that is already being held when the connection starts.

```mermaid
flowchart LR
    Config["CONFIG: settings page"] -->|Switch to RUN| Neutral["Wait for neutral gamepad input"]
    Neutral --> Run["RUN: accepts controls"]
    Run -->|Switch to CONFIG| Off["Coast and clear extra outputs"]
    Off --> Config
    Run -->|Connection lost or report timeout| Lost["Coast and clear extra outputs"]
    Lost --> Neutral
```

*The diagram shows the software states. Motor power isolation is separate.*

## Connect to the settings page

1. Set the robot on a stable surface. Physically disconnect motor power at the confirmed isolation point. Keep the controller board powered.
2. Select **CONFIG**. The mode indicator should be off.
3. Open Wi-Fi settings on your phone or computer.
4. Find **Robo8000Config**.
5. Join that network. It has no Wi-Fi password. If your device says it has no internet access, choose to stay connected.
6. Open your web browser.
7. Enter `http://192.168.4.1/` in the address bar. That is the usual address. If the page does not open, check the address printed in the robot’s [USB diagnostics](#optional-usb-diagnostics). The firmware prints the address it actually started with.
8. Look for a page headed **Robot Config**. It has **WiFi SSID**, **WiFi Password**, **API Endpoint**, **Mapping JSON** and a **Save** button.

Use the open settings network in a controlled area. The page has no sign-in, and its connection is unencrypted. Use sample credentials on a bench. Other clients connected to the network can change settings.

## Use the settings page

| Field | What it changes | Defaults and limits |
| --- | --- | --- |
| **WiFi SSID** | The name of a Wi-Fi network the robot may join in RUN. Enter it if you want the robot to attempt that connection. | Blank in the bundled defaults. Driving does not depend on this connection. The firmware accepts names up to 32 bytes. This field does not rename `Robo8000Config`. |
| **WiFi Password** | The password for that RUN network. Enter a replacement if its password has changed. | The field displays blank even if a password is saved. Leave it blank to keep the saved password. A replacement can be up to 63 bytes. The bundled stored password is empty. |
| **API Endpoint** | A saved web address for a deferred feature that would send data out of the robot. | The bundled address is a project example. Leave this field alone during normal setup. Telemetry is disabled, so editing the address does not start a data connection. A saved address must begin with `http://` or `https://`. |
| **Mapping JSON** | A text box for changing what buttons and sticks do, which way each motor turns, and how the sticks respond. | Starts with the [default mapping](#complete-default-mapping). Edit the text directly. The page has one text box for these settings. |

For a settings-only bench session, leave **WiFi SSID** and **WiFi Password** blank on a unit without saved settings. If you need a sample name, use something like `WorkshopDemo`. That name only changes the network the robot tries to join in RUN.

1. Keep a copy of your existing mapping before editing it.
2. Make your change. Leave the password field blank if you want to keep the saved one.
3. Select **Save**. Look for **Saved configuration to NVS**. Here, NVS means the memory that keeps settings when power is off.
4. Read the returned settings. If the page reports an error, use [Troubleshooting](#troubleshooting) before moving on.
5. Restart the controller board to apply mapping, motor direction, stick response, or extra-output changes. Keep motor power isolated during the restart. Saved Wi-Fi settings are read the next time the robot enters RUN.

```mermaid
flowchart LR
    Edit["Edit the form"] --> Save["Select Save"]
    Save --> Message["Check the result"]
    Message -->|Mapping or motor settings| Restart["Restart the board"]
    Message -->|Wi-Fi settings| NextRun["Read on next entry to RUN"]
```

## Connect a Bluetooth controller

![Robo-8000 next to the handheld gamepad supplied with the project photos](../Portfolio/Images/robo-8000-controller.jpg)

*Figure 3. The supplied project gamepad beside the robot. The photo records the hardware shown. Its exact model, firmware and compatibility with this revision remain unverified.*

1. With motor power isolated, turn off or disconnect other nearby gamepads from Robo-8000.
2. Move the robot’s switch to **RUN**. Wait for the mode change to finish. The indicator should be on.
3. Put the gamepad in pairing mode using the instructions for that model. Many Bluetooth Xbox controllers use a dedicated Pair button. A DualShock 4 uses SHARE and PS. These are examples from the Bluetooth library’s guide. Robo-8000 has no verified model-by-model compatibility list. [Bluepad32 model and pairing guide](https://retro.moe/bluepad32/supported_gamepads/)
4. Let the robot find the gamepad directly. Leave the sticks centred, let go of the triggers, and release the buttons.
5. Wait for the robot to receive a fresh neutral report from the selected gamepad. If it was already connected but nothing happens, briefly move and release the mapped stick with motor power isolated. This can give the gamepad a reason to send a new report. Use [USB diagnostics](#optional-usb-diagnostics) to check that the robot sees the inputs.

The robot selects a gamepad when exactly one eligible gamepad is available. The selected gamepad keeps control while connected. If it disconnects, the software commands coast and clears extra outputs. It also does this when a RUN update detects that 500 ms have passed without a new report from that gamepad. This is a software setting. The actual response time on a physical unit remains unverified.

To reconnect, bring the intended gamepad back in range and power it on. Use pairing mode again if it does not reconnect. Centre the sticks and release the buttons again. To change controllers, disconnect all connected input devices or switch CONFIG → RUN with only the intended gamepad connected. An already-connected second gamepad cannot automatically take over from the one that disconnected.

## Default controller layout

The diagram uses the common A, B, X, Y labels. It shows the default assignments from the firmware. Button labels can differ on other gamepads.

```text
                                          RB
                                   boost flag only

        LEFT STICK                        Y  Pulse
             ^                            |
          Forward                 X Toggle   B Coast
      Turn <  o  > Turn                   |
       left   |   right                  A  Hold
          Backward
```

| Control | Default action |
| --- | --- |
| Push the left stick up or down | Request forward or backward movement. |
| Push the left stick left or right | Request a left or right turn. Actual directions depend on wiring and saved motor settings. |
| Hold **B** | Tell both motors to coast. The command only applies while B is held. If the stick is still held when you release B, drive can resume. B is a software command. It provides no emergency power cut-off. |
| Press **Y** | **Pulse.** Switch an extra output on briefly, then off. Imagine a lamp blinking once. The default time is 120 ms, checked in the control loop. |
| Press **X** | **Toggle.** Change an extra output from off to on or on to off, like a light switch. |
| Hold **A** | **Hold.** Keep an extra output on only until you release the button, like a doorbell button. |
| Hold **RB** | Sets the boost flag. Motor speed is unaffected in this firmware. |

The lamp and doorbell examples describe actions. Installed accessories are unverified. The extra outputs work independently of B and are switched off when control is lost or the mode changes.

## Customise the controls

JSON is a way to write settings as names and values. For example, `"stop": "B"` means the setting named `stop` uses the B button. Names sit inside groups such as `"buttons"` or `"filters"`. Keep the quotes around words, the braces around groups, and the commas between entries. Numbers and the values `true` and `false` have no quotes.

1. With motor power isolated, open the [settings page](#connect-to-the-settings-page).
2. Copy the entire **Mapping JSON** text into a note so you can restore it.
3. Find the group and setting in the table below. Replace just the value. Make one change at a time.
4. Save and check the message. Restart the board with motor power isolated.
5. In RUN, reconnect the gamepad and let the mapped controls return to neutral. Use the [USB diagnostics](#optional-usb-diagnostics) to check what your change did.

| Change | Find this default | Example replacement | What changes |
| --- | --- | --- | --- |
| Assign a different button | Under `actions`, `"pulse": "Y"` | `"pulse": "LB"` | The left shoulder button starts the pulse. Keep the stop button on a separate control. |
| Assign a different stick | Under `axes`, `"angular": "leftStickX"` | `"angular": "rightStickX"` | Use the right stick left and right to turn. The forward and reverse control stays on the left stick. |
| Reverse the left motor | Under `motor`, `"leftMotorReversed": false` | `"leftMotorReversed": true` | Flips the commanded direction of the left motor. The right side has its own setting. Confirm the wiring and commanded direction before powered use. |
| Ignore more stick drift | Under `filters`, `"deadzone": 0.05` | `"deadzone": 0.08` | Ignores a larger range of small movement near the middle. The default ignores movement below 5% of the normalised range. |
| Make the response smoother | Under `filters`, `"smoothingAlpha": 0.20` | `"smoothingAlpha": 0.15` | Gives new input less weight and makes changes feel slower. The default gives the new value 20% of the weight. A higher value responds more quickly. |
| Flip a stick direction | Under `invert`, `"angular": false` | `"angular": true` | Flips the steering input. This changes the stick’s meaning without changing either motor’s individual direction setting. |
| Change the pulse time | Under `outputs`, `"pulseDurationMs": 120` | `"pulseDurationMs": 200` | Changes the requested pulse from 120 to 200 milliseconds. Keep the other output values as supplied. |

The settings page checks the shape of the JSON and the output pin assignments. Some mistyped stick or button names can still save. An unknown stick gives no movement command and an unknown button does nothing. Check spelling against the [mapping reference](../Firmware/Configuration.md#mapping-json).

### Complete default mapping

To restore the bundled controls, paste this whole block into **Mapping JSON**, save, and restart the board. This restores the mapping only. The network settings are separate.

```json
{
  "axes": {
    "linear": "leftStickY",
    "angular": "leftStickX"
  },
  "buttons": {
    "boost": "RB",
    "stop": "B"
  },
  "actions": {
    "pulse": "Y",
    "toggle": "X",
    "hold": "A"
  },
  "outputs": {
    "pulsePin": 25,
    "togglePin": 4,
    "holdPin": 5,
    "pulseDurationMs": 120
  },
  "filters": {
    "deadzone": 0.05,
    "smoothingAlpha": 0.20
  },
  "invert": {
    "linear": false,
    "angular": false
  },
  "motor": {
    "leftMotorReversed": false,
    "rightMotorReversed": false
  }
}
```

### Electrical settings for advanced users

The names `pulsePin`, `togglePin` and `holdPin` refer to numbered connections on the ESP32. Leave them alone when changing controls. The settings page rejects repeated pin numbers, motor and mode connections, and numbers outside the list the firmware accepts. A saved mapping with an invalid pin uses the bundled defaults at startup. Match the proposed wiring to the actual board before changing these values. [Supported pin assignments](../Hardware/Overview.md#gpio-assignments)

## Intended operating workflow

These steps describe a motor-power-isolated session. Physical driving remains unverified.

1. **Prepare.** Identify and physically disconnect motor power. Leave the controller board powered while you use the page or view diagnostics.
2. **Configure.** Use CONFIG, make any changes and save. Restart the board if you changed the mapping.
3. **Connect.** Select RUN and connect just the intended gamepad. Centre the mapped sticks, release the buttons and wait for a fresh report. Check input and movement intent with diagnostics if needed.
4. **Finish.** Let go of the controls, turn the gamepad off, and switch to CONFIG. Leave motor power isolated. Turn off the board’s separate power when you finish. Physically isolate motor power before handling a unit that has been powered for a separately approved demonstration.

Before applying motor power for a demonstration, complete the [hardware and power verification checks](../Portfolio/VERIFICATION.md#checks-before-any-powered-demonstration).

## Troubleshooting

Keep motor power disconnected while investigating.

| Problem | Possible cause | Check and next action |
| --- | --- | --- |
| **Robo8000Config** does not appear | The board has no power, is in RUN, or the Wi-Fi access point did not start. | Confirm the board is powered and select CONFIG. Wait for the switch to settle and refresh the network list. Check USB messages for the mode and any access point error. |
| Connected to Wi-Fi but the page will not open | The device left the network after detecting no internet, or the address is wrong. | Confirm you are still connected to **Robo8000Config**. Enter the full `http://192.168.4.1/` address, or use the address printed on USB. |
| Gamepad will not connect | Wrong mode, wrong pairing steps, incompatibility, a low battery, or a connection to another device. | Confirm RUN. Power or charge the gamepad and disconnect it from its previous host if needed. Follow its model’s pairing steps and check the Bluepad32 guide for its model and firmware. |
| Gamepad connects but driving remains disabled | The robot is waiting for a fresh neutral report, found more than one eligible gamepad, or detected an output setup failure. | Use one gamepad. Release the mapped controls and check serial messages. If a motor initialisation error appears, leave motor power disconnected and have the setup reviewed. |
| Gamepad disconnects or repeatedly times out | Reports are sparse, signal is poor, or the gamepad is losing power. | Charge the gamepad, move it closer, and check for repeated gaps in normal use with motor power isolated. Reconnect and centre the controls. Leave the timeout in place. |
| The robot does not respond to movement commands | CONFIG is active, motor power is isolated, or the stop button or mapping blocks the movement command. | With motor power still isolated, check `mode` and `input on`. Release B or the mapped stop button. If you changed the mapping, compare it with the defaults. |
| A motor appears to run in reverse | The motor’s orientation, wiring or saved inversion differs from the intended direction. | Isolate motor power. Check the wiring and the corresponding left or right reversal setting with the owner. Save and restart after any setting change. |
| Movement feels too sensitive | Small stick movement passes the deadzone or fresh input has too much weight. | Compare the saved settings with the defaults. Raise the deadzone slightly for drift or lower the smoothing value slightly for abrupt changes. Restart and inspect input and intent. |
| Movement feels delayed | Smoothing gives old values more weight, or gamepad reports arrive infrequently. | With power isolated, try a small increase in `smoothingAlpha` if it is set low. Check the report connection and the expected behaviour in diagnostics. |
| Changes do not take effect | The save failed, the change applies only at boot, or the saved setting is misspelt. | Reload the page to inspect saved text. Restart for mapping changes or re-enter RUN for the Wi-Fi connection. Check button and stick names. |
| Settings cannot be saved | Invalid JSON, a disallowed or duplicate pin, a long password, or a storage error. | Read the message. Restore the last valid mapping and try again. If the page says to check logs, read the USB messages before changing more settings. |
| Status indicator is unexpected | The switch is settling, a serial command changed the mode, or the board’s indicator wiring differs. | Wait, then use `mode` to check the firmware’s mode. Ask the owner to confirm which indicator to use. |
| Robot restarts when changing modes | The cause on this unit is unknown. An older build recorded a restart when entering RUN. | Keep motor power off. Save the reset and mode messages for review. The historical crash has not been reproduced or closed on the current revision. [Historical evidence](../Portfolio/VERIFICATION.md#evidence-by-type) |
| USB diagnostics are unavailable | Charge-only cable, wrong port, port already open, or missing driver. | Use a known data cable. Close other serial programs. Reconnect and select the port that appears. If the computer sees no port, confirm the board and USB driver with the owner. |

## Optional USB diagnostics

A serial terminal lets you read text from the board and send simple commands. The Arduino IDE’s Serial Monitor is one example. This workflow assumes the unit is already flashed.

1. Keep motor power isolated. Connect the board to a computer with a USB data cable, using the board’s confirmed power setup.
2. Open your serial terminal. Select the port that appears when you plug in the board. On Windows, this may be a `COM` port. If several ports appear, note which one disappears when you unplug the cable.
3. Set the speed to **115200 baud**. Choose **Newline** or **Carriage return** as the line ending.
4. Open the port. Watch for new messages. To see startup messages, restart the board only while motor power is isolated.
5. Enter `mode` and send it. The reply shows the current mode. Enter the other commands only when needed.

| Command | What it does |
| --- | --- |
| `mode` | Shows CONFIG or RUN. |
| `mode config` / `mode run` | Requests a mode change through USB. RUN still waits for neutral input. |
| `input on` / `input off` | Shows or hides stick and button readings during RUN. |
| `intent on` | Shows the processed movement request during RUN. |
| `show_config` | Shows stored settings. The saved Wi-Fi password is omitted. |
| `show_logs` | Lists other diagnostic commands. |

Check the [full diagnostics reference](../Firmware/Diagnostics.md) for logging details and limits.

## Quick reference

| Goal | What to do |
| --- | --- |
| Enter CONFIG | Physically isolate motor power. Move the switch to CONFIG. The indicator should go off. |
| Open settings | Join **Robo8000Config**. Open `http://192.168.4.1/` or use the address printed on USB. |
| Save and restart | Select **Save** and check the message. Leave the password blank to preserve it. Restart for mapping changes. |
| Enter RUN and connect | Keep motor power isolated for checks. Select RUN and pair one gamepad using its own model instructions. |
| Re-enable control | Centre the mapped controls, release stop and action buttons, and wait for a fresh report. Do this after reconnecting, returning to RUN or timing out. |
| Default controls | Left stick moves and steers. B coasts while held. Y pulses, X toggles, A holds. RB has no effect on speed. |
| Disconnect and shut down | Release controls, turn the gamepad off, return to CONFIG and switch off the board’s power when finished. |
| Remember | CONFIG and B command software-controlled coast. Physically isolate motor power for configuration and handling. Complete the [verification checks](../Portfolio/VERIFICATION.md) before a powered demonstration. |
