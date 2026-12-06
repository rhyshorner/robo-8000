# Firmware configuration

## Embedded web interface

On an already-flashed unit with motor power isolated, select CONFIG using the mode switch or `mode config`. The ESP32 starts the open Wi-Fi access point `Robo8000Config` and logs its IP address. Open that address in a browser, typically `http://192.168.4.1/`. `GET /` renders the form and `POST /save` stores the changes. The HTML and CSS are assembled in firmware. [Configuration server](../../src/webServer/config_server.cpp) · [Mode manager](../../src/system/mode_manager.cpp)

The form exposes the RUN Wi-Fi SSID and password, the stored API endpoint, and mapping JSON. It presents a blank password field. Omit it or leave it blank to preserve the stored value. Enter a replacement to change it. The HTTP page and `show_config` omit the saved password. The open AP and unauthenticated HTTP still expose newly submitted settings in transit and allow connected clients to edit configuration. Use sample credentials on a controlled bench. [Serial diagnostics](Diagnostics.md)

## Persistence and activation

| Setting | NVS key | When applied |
| --- | --- | --- |
| Station SSID and password | `wifi_ssid` and `wifi_pass` | The next entry to RUN reads the saved values. An empty SSID leaves the station connection unstarted. |
| Controller mapping and outputs | `mapping_json` | At boot. Reboot after changing bindings, action pins, timing, filters, or motor inversion. |
| API endpoint | `api_endpoint` | Stored only in the current application path. No telemetry worker starts and no controller telemetry is transmitted. |

The firmware uses the `robo8000` Preferences namespace. It falls back to defaults when Preferences is unavailable or a stored value fails validation. Mapping validation checks the JSON structure and the complete set of output pin assignments. Storage also checks the SSID and password length ceilings of 32 and 63 bytes and an endpoint prefix of `http://` or `https://`. Web requests reject invalid mappings and overlength replacement passwords before saving. Other invalid settings can fall back to defaults. The four keys are written separately, so a partially failed save can leave a mix of previous and new values. [Preferences implementation](../../src/config/preferences_storage.cpp)

## Mapping JSON

This is the [bundled default mapping](../../src/config/mapping_json.h).

```json
{
  "axes": { "linear": "leftStickY", "angular": "leftStickX" },
  "buttons": { "boost": "RB", "stop": "B" },
  "actions": { "pulse": "Y", "toggle": "X", "hold": "A" },
  "outputs": { "pulsePin": 25, "togglePin": 4, "holdPin": 5, "pulseDurationMs": 120 },
  "filters": { "deadzone": 0.05, "smoothingAlpha": 0.20 },
  "invert": { "linear": false, "angular": false },
  "motor": { "leftMotorReversed": false, "rightMotorReversed": false }
}
```

- `axes`, `buttons`, and `filters` must be JSON objects. `outputs` is optional. When supplied it must be an object, and any supplied pin must be an integer. Missing pins use the defaults. The final pin assignments must be distinct and belong to the [hardware allowlist](../Hardware/Overview.md#gpio-assignments).
- Mappable axes are `leftStickX`, `leftStickY`, `rightStickX`, `rightStickY`, `leftTrigger`, and `rightTrigger`. Buttons include A/B/X/Y, LB/RB, the stick clicks, the four D-pad directions, and `start`, `back`, and `guide`.
- Names are case-insensitive and ignore spaces, underscores, and hyphens. The mapper accepts aliases such as `lx`, `lt`, `cross`, `circle`, and `r1`. The save handler does not validate every binding name. An unknown name resolves to zero for an axis or false for a button, so review bindings before use.
- The axis deadzone zeros values whose magnitude is below the configured threshold. The smoothing update weights the current value by `smoothingAlpha` and previous output by `1 - smoothingAlpha`. The mapper accepts filter values from 0 through 1 and retains its defaults for out-of-range values at boot.
- A pulse starts on a button press and expires on a control update. A toggle flips on each new press, and a hold mirrors the button. Loss of authority or a mode transition clears all three. `buttons.boost` sets an unused intent flag. `motor` configures each motor's direction independently.

[Mapping implementation](../../src/mapping/mapping.cpp) · [Output actions](../../src/control/control.cpp)
