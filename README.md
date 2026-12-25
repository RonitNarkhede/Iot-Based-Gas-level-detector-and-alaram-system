# ESP32 gas detector with MQ-6 and Blynk

When the MQ-6 reading reaches the alarm threshold, the ESP32 turns on a buzzer and an LED. A Blynk automation sends an **email alert to Gmail** and a **push notification to the Blynk mobile app**. The dashboard updates about once a second and lets you adjust the threshold over Wi-Fi.

> [!WARNING]
> This is an educational prototype. Use a certified alarm for gas safety. The sketch reports raw ADC counts and cannot measure gas concentration in ppm or confirm that an area is safe.

```mermaid
flowchart LR
    sensor["MQ-6"] -->|AO| scale["Voltage divider"]
    scale -->|GPIO 34| esp["ESP32"]
    esp -->|GPIO 26| buzzer["Active buzzer"]
    esp -->|GPIO 27| light["LED"]
    esp <-->|Wi-Fi| app["Blynk Cloud"]
    app -->|Email| inbox["Gmail"]
    app -->|Push| phone["Blynk mobile app"]
```

## Wiring

Use a classic ESP32 development board with GPIO 34, 26 and 27 exposed. Connect all grounds together and switch off power before wiring.

| Component | Connection |
| --- | --- |
| MQ-6 module VCC | Use the supply specified for your module. The MQ-6 heater typically needs 5 V. |
| MQ-6 AO | Feed GPIO 34 through a voltage divider or suitable signal conditioner. |
| MQ-6 DO | Leave disconnected. The sketch uses only AO. |
| Active buzzer | Connect GPIO 26 to a 3.3 V compatible, active-high driver input. Power the buzzer from its rated supply. |
| Indicator LED | Connect GPIO 27 through a 330 Ω series resistor to the LED anode. Connect the cathode to ground. |

**Protect GPIO 34.** A 5 V module can drive AO above the ESP32 input range. For a module with a maximum 5 V output, one example is a 10 kΩ resistor from AO to GPIO 34 and a 10 kΩ resistor from GPIO 34 to ground. That halves 5 V to 2.5 V. Verify the divided voltage before connecting the ESP32. A divider can affect the sensor reading, so measure the baseline with the final wiring in place.

## Blynk dashboard

In [Blynk Console](https://blynk.cloud/), create an ESP32 template with Wi-Fi connectivity. Add these integer virtual pin datastreams, then create a device from the template.

| Pin | Datastream | Range | Widget | Behaviour |
| --- | --- | --- | --- | --- |
| V0 | Sensor reading | 0–4095 | Gauge | ESP32 sends raw ADC counts. |
| V1 | Alarm threshold | 1–4095 | Slider | ESP32 sends the startup threshold if connected. Moving the slider changes it. |
| V2 | Alarm state | 0–1 | LED | 1 triggers the alert automation. The ESP32 sends 0 when the alarm clears. |

## Gmail and phone notifications

The ESP32 publishes the alarm state on **V2**. Blynk Cloud handles both notifications, so the sketch needs no Gmail password. To reproduce the alerts on a new device, set up one [Blynk automation](https://docs.blynk.io/en/concepts/automations) with two actions.

1. In the device template, open **Automations**, enable **Condition** for **Alarm state (V2)** and select **Save and Apply**.
2. In Blynk Console, choose **Automations → Create Automation → Device State**. Select the detector and set the trigger to **V2 = 1**. If the condition appears as a switch, verify that **Is On** corresponds to 1.
3. Add **Send Email** and select the Blynk user whose Gmail inbox should receive the alert.
4. Add **Send In-App Notifications** for the phone user. Allow Blynk notifications in the phone settings.
5. Name the automation **Gas alarm**, save it and make sure it is enabled. If you set a **Limit Period**, Blynk can suppress further alerts during that interval.

Example message for both channels

> The MQ-6 reading on {DEVICE_NAME} has reached the alarm threshold.

Remote alerts require a connection to Blynk Cloud. The ESP32 updates V2 about once per second while connected, so a brief alarm between updates or during a connection loss can go unreported.

## Upload the sketch

1. Install the [ESP32 board package by Espressif](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html) in Arduino IDE. Install **Blynk** from Library Manager. The ESP32 package includes the Wi-Fi libraries.
2. In the `GasDetector` folder, copy [secrets.example.h](GasDetector/secrets.example.h) to `secrets.h`. Fill in the template ID, template name, device auth token, Wi-Fi network name and password in the copy.
3. Open [GasDetector.ino](GasDetector/GasDetector.ino), select your ESP32 board and serial port, then upload. Open Serial Monitor at **115200 baud**.
4. Follow your sensor manufacturer's preheat instructions. Winsen specifies at least 48 hours for its standard MQ-6 test conditions. Once the sensor is stable in clean air, reset the ESP32 with the sensor still powered to capture a fresh baseline.

Keep `secrets.h` private. Git ignores it, but you must leave it out of manual uploads and shared archives. Compiled firmware can also contain credentials.

## How the alarm works

At startup the buzzer and LED pulse three times. After attempting to connect to Wi-Fi and Blynk, the sketch waits two seconds and averages 50 readings spaced 100 ms apart. It multiplies the integer average by 1.5 and drops the fractional part. For example, a baseline of 800 gives a threshold of 1200.

The outputs turn on at or above the threshold and off below it. The local comparison runs on each pass through the loop. Serial and dashboard updates run about once a second. Restarting the board recalculates the threshold and clears any manual adjustment.

Here is an example of the switch at 1200 in Serial Monitor.

```text
Clean air ADC = 800
Threshold     = 1200
READY
ADC:1199 THR:1200 GAS:off
ADC:1200 THR:1200 GAS:ON
```

### Check the alarm without releasing gas

1. Tell the alert recipients you are testing. With the detector online and a stable reading between 2 and 4094, note the original threshold and confirm V2 is 0.
2. Lower V1 below the current reading. Check that the buzzer and LED turn on and wait for V2 to show 1.
3. Confirm that the alert arrives in Gmail and as a push notification on the phone.
4. Raise V1 above the reading. Confirm that the buzzer and LED turn off and V2 returns to 0. Restore the original threshold.

This checks the alarm and notification path. It does not establish the sensor's sensitivity to gas.

### Troubleshooting

| Symptom | What to check |
| --- | --- |
| Alarm is always on | A zero baseline produces a zero threshold. Check AO, the ground connection and sensor power before resetting. |
| Alarm never turns on | A baseline above 2730 produces a threshold above 4095. Check the divider and sensor stability, then reset in clean air. The sketch does not limit the calculated threshold. |
| Dashboard stays offline | Check the Wi-Fi and Blynk status lines in Serial Monitor. Verify the device token and network details in `secrets.h`. |
| V2 shows 1 but an alert is missing | Check the automation status, recipients and limit period. Check Gmail's Spam folder and the phone's notification permissions for Blynk. |
| V1 differs from Serial Monitor | The sketch sends the calculated threshold only if Blynk is connected at the end of startup. Use the serial value to check the active setting. |

## Build check

The [GitHub Actions workflow](.github/workflows/compile.yml) compiles for **ESP32 Dev Module** using Arduino-ESP32 3.3.5, Blynk 1.4.0 and placeholder settings. It requires no private credentials.

## References

- [Winsen MQ-6 specifications and preheat conditions](https://www.winsen-sensor.com/product/mq-6.html)
- [Espressif ADC measurement ranges](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html)
- [Blynk virtual pins](https://docs.blynk.io/en/blynk-library-firmware-api/virtual-pins)
- [Blynk email and mobile notifications](https://docs.blynk.io/en/getting-started/notification-management)
