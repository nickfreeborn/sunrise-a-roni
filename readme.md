# ESP32 Sunrise Alarm Clock

**Version:** 0.1.0  
**Platform:** ESP32  
**Framework:** Arduino  
**Language:** C++

## Overview

A simple DIY sunrise alarm clock built using an ESP32 microcontroller.

The system gradually increases the brightness and colour temperature of an LED strip before a scheduled alarm time, simulating a natural sunrise.

At the scheduled alarm time, a buzzer activates until the user dismisses it using a physical button.

## Features

- Real-time clock using DS3231 RTC.
- Programmable alarm time (currently configured in firmware).
- Gradual LED brightness increase before the alarm.
- Warm sunrise colour transitions.
- Audible alarm using an active buzzer.
- Physical button for alarm dismissal.
- Daily repeating alarm.
- Non-blocking main loop.

## Hardware Requirements

| Component | Quantity |
|---|---:|
| ESP32 DevKit | 1 |
| DS3231 RTC module | 1 |
| WS2812B LED strip | 1 |
| Active buzzer | 1 |
| Momentary push button | 1 |
| External 5V power supply | 1 |
| Connecting wires | As needed |

## Wiring

| Component | ESP32 GPIO |
|---|---|
| DS3231 SDA | GPIO 21 |
| DS3231 SCL | GPIO 22 |
| WS2812B DIN | GPIO 5 |
| Buzzer signal | GPIO 18 |
| Button | GPIO 19 |

The button should connect between GPIO 19 and GND.

**Power considerations:**
- Power the LED strip using an appropriately rated external 5V supply.
- Connect the ESP32 and LED power supply grounds together.
- Consider a 3.3V-to-5V logic level shifter for the WS2812B data signal.
- Do not power a large LED strip directly from the ESP32.

## Software Requirements

Install the following libraries using Arduino IDE Library Manager:

1. RTClib by Adafruit
2. Adafruit NeoPixel by Adafruit

## Configuration

The main configuration parameters are located at the beginning of `SunriseAlarm.ino`.

```cpp
#define LED_PIN       5
#define BUZZER_PIN    18
#define BUTTON_PIN    19

#define LED_COUNT     30
#define LED_BRIGHTNESS 255

#define SUNRISE_DURATION_MIN 30

#define ALARM_HOUR    7
#define ALARM_MINUTE  0
```

Change these values to suit the hardware and desired alarm schedule.

## Operating Sequence

1. The RTC continuously tracks the current time.
2. Thirty minutes before the alarm, the sunrise simulation begins.
3. LED brightness gradually increases.
4. LED colour transitions from dark red to orange and warm white.
5. At the scheduled alarm time, the buzzer activates.
6. Pressing the button dismisses the alarm.
7. The system resets its dismissal state on the following day.

## Getting Started

1. Connect the hardware according to the wiring table.
2. Install the required Arduino libraries.
3. Open `SunriseAlarm.ino` in Arduino IDE.
4. Select the appropriate ESP32 board.
5. Select the correct USB port.
6. Upload the firmware.
7. Open Serial Monitor at 115200 baud.
8. Verify that the RTC is detected and the clock displays the correct time using your own RTC test if necessary.

**Important:** If the RTC has lost power, the firmware sets its time to the compilation timestamp. Otherwise, it retains its existing time. Set the RTC to the correct local time before normal operation.

## Current Limitations

This is an initial firmware prototype.

The following features are not yet implemented:

- OLED display.
- User-adjustable alarm time.
- Snooze functionality.
- Multiple alarms.
- Persistent alarm configuration.
- Wi-Fi time synchronization.
- Automatic brightness calibration.
- More realistic sunrise colour and brightness curves.

The current alarm configuration is hardcoded and the alarm dismissal state is held in RAM.

## Future Development

Potential future improvements:

| Feature | Description |
|---|---|
| OLED interface | Display time, alarm and system status |
| Rotary encoder | Adjust alarm time and settings |
| Snooze | Temporarily postpone the alarm |
| NVS storage | Save settings across reboots |
| NTP synchronization | Synchronize time over Wi-Fi |
| Light sensor | Adapt brightness to ambient lighting |
| Enclosure | Build a finished physical alarm clock |

## License

Personal DIY project. Modify and extend the firmware as needed.