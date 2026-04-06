#include <Arduino.h>
#include <WiFi.h>
#include <ESP32Servo.h>
#include <time.h>

// ── Configuration ───────────────────────────────────────────────
const char *WIFI_SSID     = "YOUR_SSID";
const char *WIFI_PASSWORD = "YOUR_PASSWORD";

const int SERVO_PIN       = 13;
const int TRIGGER_HOUR    = 7;   // 7:00 AM
const int TRIGGER_MINUTE  = 0;
const int ROTATE_SECONDS  = 5;

// Continuous-rotation servo values (microseconds)
// 1500 = stop, <1500 = one direction, >1500 = other direction
const int SERVO_FULL_SPEED = 2000;
const int SERVO_STOP       = 1500;

// NTP
const char *NTP_SERVER     = "pool.ntp.org";
const long GMT_OFFSET_SEC  = 3600;      // UTC+1 (adjust to your timezone)
const int  DAYLIGHT_OFFSET = 3600;      // +1h DST (set 0 if no DST)

// ── Globals ─────────────────────────────────────────────────────
Servo servo;
bool triggeredToday = false;

void connectWiFi() {
    Serial.printf("Connecting to %s", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.printf("\nConnected – IP: %s\n", WiFi.localIP().toString().c_str());
}

void syncTime() {
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET, NTP_SERVER);
    Serial.print("Waiting for NTP sync");
    struct tm t;
    while (!getLocalTime(&t)) {
        Serial.print(".");
        delay(1000);
    }
    Serial.printf("\nTime: %02d:%02d:%02d\n", t.tm_hour, t.tm_min, t.tm_sec);
}

void activateServo() {
    Serial.println("Activating servo...");
    servo.attach(SERVO_PIN);
    servo.writeMicroseconds(SERVO_FULL_SPEED);
    delay(ROTATE_SECONDS * 1000);
    servo.writeMicroseconds(SERVO_STOP);
    servo.detach();
    Serial.println("Servo stopped.");
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    connectWiFi();
    syncTime();
}

void loop() {
    struct tm t;
    if (!getLocalTime(&t)) {
        delay(1000);
        return;
    }

    // Trigger once at the target time
    if (t.tm_hour == TRIGGER_HOUR && t.tm_min == TRIGGER_MINUTE && !triggeredToday) {
        activateServo();
        triggeredToday = true;
    }

    // Reset the flag after the trigger minute passes
    if (t.tm_min != TRIGGER_MINUTE) {
        triggeredToday = false;
    }

    delay(1000);
}
