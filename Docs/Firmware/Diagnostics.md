# Firmware diagnostics

Use a serial terminal at **115200 baud** with a CR or LF line ending. Startup logs the ESP32 reset reason and reports a motor initialization failure if the firmware detects one. Mode logs describe the active mode and the configuration AP prints its address. For a Windows USB-to-serial connection that actually uses a CP210x bridge, consult the [Silicon Labs driver page](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers).

| Command | Behaviour |
| --- | --- |
| `mode` or `mode show` | Print the current operating mode. |
| `mode config`, `mode run`, `mode toggle` | Request a transition. CONFIG clears outputs. RUN waits for a fresh neutral report before enabling control. |
| `heartbeat on/off` | Toggle heartbeat messages every 50 scheduler ticks. |
| `input on/off` | Toggle normalized axes, triggers, and button snapshots. Enabled by default, with a 250 ms reporting interval during RUN. |
| `buttons on/off` | Log changes to the pressed-button set. |
| `intent on/off` | Log processed linear and angular intent every 50 RUN updates. |
| `battery_log on/off` | Include the controller's battery reading in periodic input logs. |
| `show_battery` | Read the selected controller's cached battery value, if a controller is selected. |
| `show_config` | Print loaded config fields with the stored Wi-Fi password omitted. |
| `show_logs` | Print logging flags and the command list. |

The battery display adds a percent sign to the raw Bluepad32 value. The upstream scale uses 0 for unavailable and 255 for full, so the printed number cannot be interpreted as a percentage. The logger can truncate long messages. Use log output to inspect software state and use hardware measurements to establish signal timing or stopping behaviour. [Serial commands](../../src/system/serial_commands.cpp) · [Input logging](../../src/control/control.cpp) · [Bluepad32 Arduino API](https://retro.moe/bluepad32/programmers_guide_arduino/)

The repository includes an outer-loop execution profiler for minimum, average, and maximum runtime. Its hooks are commented out in the current sketch, and the verification record contains no profiler measurements. [Profiler](../../src/utils/loop_profiler.cpp) · [Sketch](../../robo-8000.ino) · [Verification record](../Portfolio/VERIFICATION.md)
