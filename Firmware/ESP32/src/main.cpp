#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <Adafruit_NeoPixel.h>

// ==========================================
// CONFIGURATION
// ==========================================

// GPIO pins
#define LED_PIN       5
#define BUZZER_PIN    18
#define BUTTON_PIN    19

// LED settings
#define LED_COUNT     30
#define LED_BRIGHTNESS 255

// Sunrise settings
#define SUNRISE_DURATION_MIN 30

// Alarm settings
#define ALARM_HOUR    7
#define ALARM_MINUTE  0

// Timing
#define LED_UPDATE_INTERVAL 50
#define BUTTON_DEBOUNCE_MS  50

// ==========================================
// HARDWARE OBJECTS
// ==========================================

RTC_DS3231 rtc;

Adafruit_NeoPixel strip(
  LED_COUNT,
  LED_PIN,
  NEO_GRB + NEO_KHZ800
);

// ==========================================
// GLOBAL STATE
// ==========================================

bool alarmActive = false;

int triggeredDay = -1;
int dismissedDay = -1;

unsigned long lastLedUpdate = 0;

bool lastButtonReading = HIGH;
bool stableButtonState = HIGH;

unsigned long lastDebounceTime = 0;

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  // GPIO
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(BUZZER_PIN, LOW);

  // LEDs
  strip.begin();
  strip.setBrightness(LED_BRIGHTNESS);
  strip.clear();
  strip.show();

  // RTC
  Wire.begin(21, 22);

  if (!rtc.begin()) {

    Serial.println("ERROR: RTC not found!");

    while (true) {
      delay(1000);
    }

  }

  if (rtc.lostPower()) {

    Serial.println("RTC lost power.");

    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  }

  Serial.println("Sunrise Alarm Initialized.");

}

// ==========================================
// DATE HELPER
// ==========================================

int getDateKey(DateTime now) {

  return now.year() * 10000
       + now.month() * 100
       + now.day();

}

// ==========================================
// DISMISS ALARM
// ==========================================

void dismissAlarm() {

  DateTime now = rtc.now();

  dismissedDay = getDateKey(now);

  alarmActive = false;

  digitalWrite(BUZZER_PIN, LOW);

  strip.clear();
  strip.show();

  Serial.println("Alarm dismissed.");

}


// ==========================================
// BUTTON HANDLING
// ==========================================

void checkButton() {

  bool reading = digitalRead(BUTTON_PIN);

  // Detect changes in raw button state
  if (reading != lastButtonReading) {

    lastDebounceTime = millis();

  }

  // Accept state after debounce period
  if ((millis() - lastDebounceTime) > BUTTON_DEBOUNCE_MS) {

    if (reading != stableButtonState) {

      stableButtonState = reading;

      // Detect button press
      if (stableButtonState == LOW && alarmActive) {

        dismissAlarm();

      }

    }

  }

  lastButtonReading = reading;

}

// ==========================================
// ALARM LOGIC
// ==========================================

void checkAlarm(DateTime now) {

  int today = getDateKey(now);

  DateTime alarmTime(
    now.year(),
    now.month(),
    now.day(),
    ALARM_HOUR,
    ALARM_MINUTE,
    0
  );

  // Trigger only once per day
  if (now.unixtime() >= alarmTime.unixtime()
      && triggeredDay != today
      && dismissedDay != today) {

    alarmActive = true;

    triggeredDay = today;

    Serial.println("ALARM TRIGGERED!");

  }

  // Buzzer control
  digitalWrite(
    BUZZER_PIN,
    alarmActive ? HIGH : LOW
  );

}

// ==========================================
// SUNRISE COLOUR GENERATION
// ==========================================

void setSunriseColor(float progress) {

  progress = constrain(progress, 0.0, 1.0);

  // Colour interpolation
  // Dark red -> Orange -> Warm white

  float red = 255.0;

  float green = 30.0 + (150.0 * progress);

  float blue = 5.0 + (95.0 * progress);

  // Gradual brightness curve
  float brightness = progress * progress;

  uint8_t finalRed =
    (uint8_t)(red * brightness);

  uint8_t finalGreen =
    (uint8_t)(green * brightness);

  uint8_t finalBlue =
    (uint8_t)(blue * brightness);

  uint32_t color = strip.Color(
    finalRed,
    finalGreen,
    finalBlue
  );

  for (int i = 0; i < LED_COUNT; i++) {

    strip.setPixelColor(i, color);

  }

  strip.show();

}

// ==========================================
// SUNRISE LOGIC
// ==========================================

void updateSunrise(DateTime now) {

  if (millis() - lastLedUpdate < LED_UPDATE_INTERVAL) {
    return;
  }

  lastLedUpdate = millis();

  int today = getDateKey(now);

  DateTime alarmTime(
    now.year(),
    now.month(),
    now.day(),
    ALARM_HOUR,
    ALARM_MINUTE,
    0
  );

  uint32_t alarmTimestamp = alarmTime.unixtime();

  uint32_t sunriseStart =
    alarmTimestamp - SUNRISE_DURATION_MIN * 60;

  uint32_t currentTimestamp = now.unixtime();

  float progress = 0.0;

  // Calculate sunrise progression
  if (currentTimestamp >= sunriseStart &&
      currentTimestamp < alarmTimestamp) {

    progress =
      (float)(currentTimestamp - sunriseStart) /
      (float)(SUNRISE_DURATION_MIN * 60);

  }

  // Keep lights on after alarm triggers
  if (alarmActive) {

    progress = 1.0;

  }

  // Keep lights off after dismissal for today
  if (dismissedDay == today) {

    progress = 0.0;

  }

  setSunriseColor(progress);

}
// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  DateTime now = rtc.now();

  checkButton();

  checkAlarm(now);

  updateSunrise(now);

}