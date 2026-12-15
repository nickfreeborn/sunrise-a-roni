#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <Adafruit_NeoPixel.h>
#include <WiFiUdp.h>
#include <WiFiS3.h>

// ==========================================
// 1. USER CONFIGURATION
// ==========================================

// Wi-Fi credentials
const char WIFI_SSID[] = "YOUR_WIFI_NAME";
const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

// Timezone configuration
// Sydney: UTC+10 standard time, UTC+11 daylight saving.
// Change this offset when daylight saving changes.
const long UTC_OFFSET_SECONDS = 10L * 3600L;

// Alarm configuration
const int ALARM_HOUR = 7;
const int ALARM_MINUTE = 0;

// Sunrise configuration
const int SUNRISE_DURATION_MIN = 30;

// LED configuration
#define LED_PIN 5
#define LED_COUNT 30
#define LED_BRIGHTNESS 255

// Other GPIO
#define BUZZER_PIN 6
#define BUTTON_PIN 7

// Timing
const unsigned long LED_UPDATE_INTERVAL = 50;
const unsigned long BUTTON_DEBOUNCE_MS = 50;
const unsigned long NTP_SYNC_INTERVAL = 86400000UL;

// ==========================================
// 2. HARDWARE OBJECTS
// ==========================================

RTC_DS3231 rtc;

Adafruit_NeoPixel strip(
  LED_COUNT,
  LED_PIN,
  NEO_GRB + NEO_KHZ800
);

WiFiUDP udp;

// NTP configuration
const char NTP_SERVER[] = "pool.ntp.org";
const unsigned int NTP_PORT = 2390;

byte ntpPacket[48];

// ==========================================
// 3. GLOBAL STATE
// ==========================================

bool alarmActive = false;

int triggeredDay = -1;
int dismissedDay = -1;
int observedDay = -1;

unsigned long lastLedUpdate = 0;
unsigned long lastNtpSync = 0;

bool lastButtonReading = HIGH;
bool stableButtonState = HIGH;

unsigned long lastDebounceTime = 0;



// ==========================================
// 7. WIFI CONNECTION
// ==========================================

void connectWiFi() {

  Serial.print("Connecting to Wi-Fi");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - startTime < 15000) {

    delay(250);
    Serial.print(".");

  }

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("\nWi-Fi connected!");

    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

  }
  else {

    Serial.println("\nWi-Fi unavailable. Using RTC.");

  }

}

// ==========================================
// 8. NTP TIME SYNCHRONIZATION
// ==========================================

bool syncTimeFromNTP() {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  Serial.println("Synchronizing time with NTP...");

  udp.begin(NTP_PORT);

  memset(ntpPacket, 0, sizeof(ntpPacket));

  ntpPacket[0] = 0b11100011;
  ntpPacket[1] = 0;
  ntpPacket[2] = 6;
  ntpPacket[3] = 0xEC;

  ntpPacket[12] = 49;
  ntpPacket[13] = 0x4E;
  ntpPacket[14] = 49;
  ntpPacket[15] = 52;

  udp.beginPacket(NTP_SERVER, 123);
  udp.write(ntpPacket, sizeof(ntpPacket));
  udp.endPacket();

  unsigned long startTime = millis();

  while (millis() - startTime < 2000) {

    int packetSize = udp.parsePacket();

    if (packetSize >= 48) {

      udp.read(ntpPacket, 48);

      // Extract NTP seconds
      unsigned long secondsSince1900 =
        ((unsigned long)ntpPacket[40] << 24) |
        ((unsigned long)ntpPacket[41] << 16) |
        ((unsigned long)ntpPacket[42] << 8) |
        ((unsigned long)ntpPacket[43]);

      const unsigned long NTP_UNIX_OFFSET =
        2208988800UL;

      if (secondsSince1900 <= NTP_UNIX_OFFSET) {
        break;
      }

      unsigned long unixTime =
        secondsSince1900 - NTP_UNIX_OFFSET;

      // Convert UTC to configured local time
      unixTime += UTC_OFFSET_SECONDS;

      rtc.adjust(DateTime(unixTime));

      udp.stop();

      Serial.println("NTP synchronization successful!");

      lastNtpSync = millis();

      return true;

    }

    delay(10);

  }

  udp.stop();

  Serial.println("NTP synchronization failed.");

  return false;

}

// ==========================================
// 4. SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(BUZZER_PIN, LOW);

  // Initialize LEDs
  strip.begin();
  strip.setBrightness(LED_BRIGHTNESS);
  strip.clear();
  strip.show();

  // Initialize I2C
  Wire.begin();

  // Initialize RTC
  if (!rtc.begin()) {

    Serial.println("ERROR: DS3231 not detected!");

    while (true) {
      delay(1000);
    }

  }

  if (rtc.lostPower()) {

    Serial.println("RTC lost power. Setting compile time.");

    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  }

  Serial.println("RTC initialized.");

  // Connect to Wi-Fi
  connectWiFi();

  // Attempt initial NTP synchronization
  if (WiFi.status() == WL_CONNECTED) {
    syncTimeFromNTP();
  }

  Serial.println("Sunrise Alarm Ready!");

}

// ==========================================
// 6. DATE HELPER
// ==========================================

int getDateKey(DateTime now) {

  return now.year() * 10000
       + now.month() * 100
       + now.day();

}

// ==========================================
// 9. ALARM LOGIC
// ==========================================

void checkAlarm(DateTime now) {

  int today = getDateKey(now);

  // Reset daily state when date changes
  if (observedDay != today) {

    observedDay = today;

    alarmActive = false;

    Serial.println("New day detected.");

  }

  DateTime alarmTime(
    now.year(),
    now.month(),
    now.day(),
    ALARM_HOUR,
    ALARM_MINUTE,
    0
  );

  if (now.unixtime() >= alarmTime.unixtime() &&
      triggeredDay != today &&
      dismissedDay != today) {

    alarmActive = true;

    triggeredDay = today;

    Serial.println("ALARM TRIGGERED!");

  }

  digitalWrite(
    BUZZER_PIN,
    alarmActive ? HIGH : LOW
  );

}

// ==========================================
// 11. LED COLOR GENERATION
// ==========================================

void setSunriseColor(float progress) {

  progress = constrain(progress, 0.0, 1.0);

  // Smooth brightness curve
  float brightness = progress * progress;

  // Dark red -> Orange -> Warm white
  float red = 255.0;
  float green = 30.0 + (150.0 * progress);
  float blue = 5.0 + (95.0 * progress);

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
// 10. SUNRISE CONTROLLER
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
    alarmTimestamp - SUNRISE_DURATION_MIN * 60UL;

  uint32_t currentTimestamp = now.unixtime();

  float progress = 0.0;

  if (currentTimestamp >= sunriseStart &&
      currentTimestamp < alarmTimestamp) {

    progress =
      (float)(currentTimestamp - sunriseStart) /
      (float)(SUNRISE_DURATION_MIN * 60UL);

  }

  if (alarmActive) {
    progress = 1.0;
  }

  if (dismissedDay == today) {
    progress = 0.0;
  }

  setSunriseColor(progress);

}

// ==========================================
// 13. DISMISS ALARM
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
// 12. BUTTON HANDLING
// ==========================================

void checkButton() {

  bool reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonReading) {

    lastDebounceTime = millis();

  }

  if (millis() - lastDebounceTime > BUTTON_DEBOUNCE_MS) {

    if (reading != stableButtonState) {

      stableButtonState = reading;

      if (stableButtonState == LOW && alarmActive) {

        dismissAlarm();

      }

    }

  }

  lastButtonReading = reading;

}

// ==========================================
// 5. MAIN LOOP
// ==========================================

void loop() {

  DateTime now = rtc.now();

  checkButton();

  checkAlarm(now);

  updateSunrise(now);

  // Periodic Wi-Fi time synchronization
  if (millis() - lastNtpSync >= NTP_SYNC_INTERVAL) {

    if (WiFi.status() == WL_CONNECTED) {
      syncTimeFromNTP();
    }

    lastNtpSync = millis();

  }

}