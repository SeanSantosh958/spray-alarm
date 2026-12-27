// Spray Alarm: sprays you with water until you get up and press the button.
// Board:     ESP32 Dev Module
// Libraries: ESP32Servo, Adafruit SSD1306, Adafruit GFX

#include <WiFi.h>
#include <Wire.h>
#include <time.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include "alarm.h"
#include "secrets.h"  // your Wi-Fi name and password, see secrets.example.h

// ---- Change these ----
const int ALARM_HOUR = 8;      // 24-hour clock
const int ALARM_MINUTE = 0;
const int REST_ANGLE = 20;     // motor position with the trigger loose
const int PULL_ANGLE = 110;    // motor position with the trigger pulled
const char* TIME_ZONE = "EST5EDT,M3.2.0,M11.1.0";  // Toronto
// ----------------------

const int BUTTON_PIN = 4;
const int SERVO_PIN = 18;
const int BUZZER_PIN = 25;
const int BUZZER_ON = HIGH;    // use LOW if your buzzer beeps when it shouldn't
const int BUZZER_OFF = BUZZER_ON == HIGH ? LOW : HIGH;

SprayAlarm alarmClock(ALARM_HOUR, ALARM_MINUTE);
Servo trigger;
Adafruit_SSD1306 screen(128, 64, &Wire, -1);
bool screenOk = false;

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);  // reads LOW when pressed
  digitalWrite(BUZZER_PIN, BUZZER_OFF);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, BUZZER_OFF);

  trigger.setPeriodHertz(50);
  trigger.attach(SERVO_PIN, 500, 2500);
  trigger.write(REST_ANGLE);

  screenOk = screen.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!screenOk) Serial.println("Screen not found. The alarm still works.");

  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  configTzTime(TIME_ZONE, "pool.ntp.org");
}

void showScreen(bool timeKnown, const struct tm& t) {
  if (!screenOk) return;
  screen.clearDisplay();
  screen.setTextColor(SSD1306_WHITE);

  screen.setTextSize(4);
  screen.setCursor(4, 4);
  if (timeKnown) screen.printf("%02d:%02d", t.tm_hour, t.tm_min);
  else screen.print("--:--");

  screen.setTextSize(1);
  screen.setCursor(4, 50);
  switch (alarmClock.current()) {
    case SprayAlarm::WAITING:
      if (timeKnown) screen.printf("Alarm %02d:%02d", ALARM_HOUR, ALARM_MINUTE);
      else screen.print("Getting the time...");
      break;
    case SprayAlarm::WARNING:   screen.print("GET UP. LAST CHANCE."); break;
    case SprayAlarm::ATTACK:    screen.print("YOU WERE WARNED"); break;
    case SprayAlarm::BEEP_ONLY: screen.print("Out of mercy sprays"); break;
  }
  screen.display();
}

void loop() {
  uint32_t now = millis();

  struct tm t = {};
  bool timeKnown = getLocalTime(&t, 0);
  int minuteOfDay = timeKnown ? t.tm_hour * 60 + t.tm_min : -1;

  bool buttonDown = digitalRead(BUTTON_PIN) == LOW;
  alarmClock.update(minuteOfDay, buttonDown, now);

  // Only talk to the motor when something changes.
  static bool wasPulling = false;
  bool pull = alarmClock.pulling(now);
  if (pull != wasPulling) {
    trigger.write(pull ? PULL_ANGLE : REST_ANGLE);
    wasPulling = pull;
  }

  digitalWrite(BUZZER_PIN, alarmClock.beeping(now) ? BUZZER_ON : BUZZER_OFF);

  static uint32_t lastDraw = 0;
  if (now - lastDraw >= 250) {
    lastDraw = now;
    showScreen(timeKnown, t);
  }
  delay(5);
}
