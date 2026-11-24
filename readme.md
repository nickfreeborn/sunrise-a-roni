# Sunrise Alarm Clock

A DIY sunrise alarm clock built using an Arduino-compatible microcontroller, an RTC module, and an addressable LED strip.

The project gradually illuminates an LED strip before a scheduled alarm, simulating a natural sunrise. At the configured alarm time, an audible alarm activates until dismissed by the user.

The project currently supports two hardware platforms:

- ESP32
- Arduino UNO R4 WiFi

Both implementations share the same core functionality but have platform-specific firmware and hardware configurations.

## Features

- Real-time clock using DS3231 RTC.
- Gradual sunrise simulation.
- Warm red-to-orange-to-white LED transitions.
- Configurable sunrise duration.
- Scheduled daily alarm.
- Audible alarm using an active buzzer.
- Physical button for alarm dismissal.
- Wi-Fi connectivity (platform dependent).
- NTP time synchronization.
- RTC fallback when Wi-Fi is unavailable.

## Hardware Platforms

| Feature | ESP32 | Arduino UNO R4 WiFi |
|---|---|---|
| Microcontroller | ESP32 | Renesas RA4M1 |
| Wi-Fi | Built-in | Built-in |
| Bluetooth | BLE / Classic depending on module | BLE |
| Logic voltage | 3.3V | 5V |
| RTC | DS3231 | DS3231 |
| LED strip | WS2812B | WS2812B |
| Alarm buzzer | Active buzzer | Active buzzer |
| Dismiss button | Supported | Supported |
| NTP synchronization | Supported in future/current implementation dependent | Supported |

## Repository Structure

```text
SunriseAlarm/
│
├── README.md
│
├── firmware/
│   ├── esp32/
│   │   └── SunriseAlarm.ino
│   │
│   └── uno-r4-wifi/
│       └── SunriseAlarm.ino
│
├── docs/
│   ├── wiring.md
│   └── development-roadmap.md
│
└── LICENSE
```

## Hardware Requirements

The following components are used in both implementations:

| Component | Quantity |
|---|---:|
| ESP32 or Arduino UNO R4 WiFi | 1 |
| DS3231 RTC module | 1 |
| WS2812B LED strip | 1 |
| Active buzzer | 1 |
| Momentary push button | 1 |
| External regulated 5V supply | 1 |
| Connecting wires | As required |

## Wiring

### ESP32

| Component | ESP32 GPIO |
|---|---:|
| DS3231 SDA | GPIO 21 |
| DS3231 SCL | GPIO 22 |
| WS2812B DIN | GPIO 5 |
| Buzzer | GPIO 18 |
| Dismiss button | GPIO 19 |

### Arduino UNO R4 WiFi

| Component | Arduino pin |
|---|---|
| DS3231 SDA | SDA |
| DS3231 SCL | SCL |
| WS2812B DIN | D5 |
| Buzzer | D6 |
| Dismiss button | D7 |

The push button connects between its assigned GPIO and GND.

### Power considerations

- Power the LED strip using an appropriately rated external 5V supply.
- Connect the external supply ground to the microcontroller ground.
- Use a suitable logic level shifter for the ESP32 LED data signal.
- Consider a level shifter for the UNO R4 if required by the LED strip.
- Use a transistor driver if the buzzer exceeds the GPIO current rating.
- Never power a large LED strip directly from the microcontroller.

## Software Requirements

### ESP32

Install:
- ESP32 board package.
- RTClib by Adafruit.
- Adafruit NeoPixel by Adafruit.

### Arduino UNO R4 WiFi

Install:
- Arduino UNO R4 board package.
- RTClib by Adafruit.
- Adafruit NeoPixel by Adafruit.
- WiFiS3 by Arduino.

WiFiS3 is normally included with the UNO R4 board package.

## Firmware

Each hardware platform has its own firmware implementation.

### ESP32

Location:

`firmware/esp32/SunriseAlarm.ino`

Upload using Arduino IDE with the appropriate ESP32 board selected.

### Arduino UNO R4 WiFi

Location:

`firmware/uno-r4-wifi/SunriseAlarm.ino`

Upload using Arduino IDE with Arduino UNO R4 WiFi selected.

Do not upload one platform's firmware to the other platform without adapting its hardware configuration and libraries.

## Configuration

The alarm and sunrise parameters are configured within each platform's firmware.

Typical settings include:

```cpp
#define LED_COUNT 30
#define SUNRISE_DURATION_MIN 30

#define ALARM_HOUR 7
#define ALARM_MINUTE 0
```

Wi-Fi credentials and timezone configuration are platform-specific.

Avoid committing personal Wi-Fi credentials to a public repository.

## How It Works

1. The microcontroller initializes the RTC, LEDs, buzzer and button.
2. The RTC maintains the current time.
3. If configured, Wi-Fi connects and synchronizes the clock through NTP.
4. The sunrise simulation starts before the configured alarm time.
5. LED brightness gradually increases.
6. LED colour transitions from dark red to orange and warm white.
7. At the scheduled alarm time, the buzzer activates.
8. The user presses the dismissal button to stop the alarm and turn off the LEDs.

If Wi-Fi is unavailable, the RTC continues to provide timekeeping.

## Current Limitations

This project is currently an early prototype.

- Alarm configuration is hardcoded.
- Dismissal state is not yet persistent across power cycles.
- Snooze functionality is not implemented.
- No display interface is currently implemented.
- Automatic daylight saving adjustment is not yet implemented.
- Sunrise colour and brightness curves are still being refined.
- Platform implementations may not have identical feature parity.

## Development Roadmap

| Version | Planned functionality |
|---|---|
| 0.1.0 | Initial ESP32 implementation |
| 0.2.0 | Arduino UNO R4 WiFi implementation |
| 0.3.0 | OLED display and rotary encoder |
| 0.4.0 | Snooze and multiple alarms |
| 0.5.0 | Persistent settings |
| 0.6.0 | Automatic timezone and daylight saving support |
| 0.7.0 | Web-based alarm configuration |
| 1.0.0 | Finished hardware enclosure and polished firmware |

## Future Architecture

As the project grows, the firmware may be refactored into shared application modules and platform-specific hardware interfaces.

Potential modules:

- `AlarmManager`
- `SunriseController`
- `ClockManager`
- `DisplayManager`
- `WiFiManager`
- `SettingsManager`

The aim is to maintain consistent behaviour across both hardware platforms while allowing each implementation to use its own hardware-specific libraries.

## License

Personal DIY project. Modify and extend as required.