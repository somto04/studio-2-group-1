# Client firmware and LED control

This client runs on a Raspberry Pi Pico 2 W with the Arduino-Pico framework. It
reads the light sensor, microphone, inertial sensor, and BLE beacons. The sensor
readings feed the LED policy in `src/clientMain.cpp`, in `updateLedControl()`.

## Which LEDs the firmware controls

There are two separate LED outputs:

| Output | What it does | Brightness control |
| --- | --- | --- |
| Pico 2 W built-in status LED (`LED_BUILTIN`) | Flashes briefly at startup, then mirrors the final LED on/off decision | No; indicator only |
| GP28 (GPIO 28, physical header pin 34) | PWM output intended for an external LED or LED driver | Yes |

The built-in LED is controlled through the Pico W wireless chip, so it is not
the same thing as GPIO 28. The built-in LED lets you see when the policy wants
the light on, but it does not prove an external LED is wired to GP28. GP28 needs
an external LED circuit connected to the board ground; use a suitable resistor
or driver and do not connect a high-current LED directly to a Pico GPIO.

The labels L1, L2, and L3 have not been identified from this firmware. No code
in this project addresses those labels specifically. They may be components or
LEDs on an attached board, so their connection would need to be traced before
the firmware could control them.

At startup, `setup()` briefly drives GP28 to full PWM and turns on
`LED_BUILTIN` for 300 ms, then switches both off and enables normal LED updates.
During normal operation, the built-in LED mirrors `ledOn`; GP28 receives the
calculated PWM value or zero.

## LED decision rules

The rules below describe the current implementation:

1. **Zone gate:** `LED_REQUIRE_LOCALIZED_ZONE` is currently `false`, so zone
   checking is bypassed during testing. If changed to `true`, the current
   `ZoneNumber` must match one of the values in `controlledZones` (currently
   zones 1, 2, and 3). Zone 0 means localisation has not assigned a zone.
2. **Motion request:** the existing gyro comparison sets
   `ledMotionDetected` when any gyro axis changes by more than 300 from the
   previous reading. Motion requests light only when the clear-light reading
   is below `AMBIENT_LIGHT_ON_THRESHOLD`.
3. **Sound request:** microphone RMS at or above `SOUND_ON_THRESHOLD` sets the
   sound flag. The flag expires after one second without a recent microphone
   sample. Sound requests light only below the same ambient-light threshold.
4. **Tilt request:** accelerometer roll at or above
   `TILT_ON_ANGLE_DEGREES` requests light regardless of ambient level. The
   current threshold is 25 degrees.
5. **Final on/off state:** the output is on when the zone gate passes and tilt
   or a qualifying dim-room motion/sound request is active. Otherwise the
   outputs are off.

In compact form:

```text
ledOn = zoneSelected AND (tiltLedEnabled OR
         (roomIsDim AND (ledMotionDetected OR ledSoundDetected)))
```

## Brightness calculation

GP28 uses PWM values from 0 to 255. Ambient light is read from the BH1745
sensor's clear channel (`rgbc[3]`); this is a raw sensor reading, not a lux
measurement.

- At or above the threshold, the base requested brightness is
  `LED_MIN_BRIGHTNESS` (20).
- Below the threshold, the base brightness scales from 255 in very low readings
  down toward 20 as the reading approaches 1000.
- While tilt is active, `tiltBrightness` scales the request from the minimum
  toward that ambient-based brightness. It rises as roll increases beyond 25
  degrees, reaching its maximum by 90 degrees.
- When `ledOn` is false, GP28 is written as 0 regardless of the calculated
  brightness.

The current configuration values are:

| Name | Value | Purpose |
| --- | ---: | --- |
| `AMBIENT_LIGHT_ON_THRESHOLD` | 1000 | Below this raw clear-channel reading, motion/sound can activate the LED |
| `SOUND_ON_THRESHOLD` | 100.0 | Microphone RMS needed to set the sound request |
| `TILT_ON_ANGLE_DEGREES` | 25.0 | Absolute roll angle that activates tilt control |
| `LED_MIN_BRIGHTNESS` | 20 | Minimum nonzero GP28 PWM request |
| `LED_MAX_BRIGHTNESS` | 255 | Maximum GP28 PWM request |
| `LED_REQUIRE_LOCALIZED_ZONE` | `false` | Whether a selected BLE zone is required |
| `controlledZones` | `{1, 2, 3}` | Zones allowed when zone checking is enabled |

These are starting values for the assembled device and room. The sound number
is raw microphone RMS, not calibrated sound pressure. Tune thresholds from
actual serial readings if the triggers are too sensitive or not sensitive
enough.

## How the code is connected

- `setup()` configures GP28 and the built-in LED, runs the short boot check,
  then sets `ledInitialized` so the normal update function may drive outputs.
- The motion/tilt reading function updates `ledMotionDetected`,
  `tiltLedEnabled`, and `tiltBrightness` from inertial sensor data.
- The microphone processing code updates `ledSoundDetected` when an RMS sample
  reaches the sound threshold and records its time for the one-second expiry.
- `readLightMeasurements()` copies the BH1745 clear-channel value into
  `rgbc[3]` and calls `updateLedControl()`.
- `updateLedControl()` expires stale sound, applies the zone and sensor rules,
  calculates brightness, writes GP28 PWM, updates the built-in indicator, and
  prints periodic diagnostic values.

The busyness classifier is separate. Its classification result is published
but does not currently activate the LED; the sound trigger uses microphone RMS
directly.

## Serial diagnostics and troubleshooting

Open the serial monitor at **115200 baud**. About once per second, the firmware
prints a line containing `zone`, `clear`, `soundRMS`, `motion`, `tilt`,
`soundTrigger`, `on`, and `pwm`:

- `zone` is the current BLE zone number.
- `clear` is the ambient sensor's raw clear-channel reading.
- `soundRMS` is the current microphone RMS value.
- `motion`, `tilt`, and `soundTrigger` show which input requests are active.
- `on` is the final policy decision after the zone gate.
- `pwm` is the value requested on GP28 (zero means off).

If the built-in LED flashes at boot but the external LED does not, the firmware
is running; check the external LED connection to GP28, its polarity, resistor
or driver, and ground. If the built-in LED stays off during normal operation,
check the serial flags and `on` value to see which condition is missing. If
GP28 should only respond in selected zones, enable
`LED_REQUIRE_LOCALIZED_ZONE` after BLE localisation is working.
