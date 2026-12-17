// Smart Medicine Dispenser - ESP32 + 28BYJ-48 stepper (ULN2003 driver)
// Serial Monitor at 115200, line ending "Newline". Commands:
//   PATIENT Ravi
//   ADD 4 1 30 2026-12-18 08:00 30 Crocin
//       (compartment, patient no, pills, start date, time, days, medicine)
//   LIST
#include <WiFi.h>
#include <Stepper.h>
#include <time.h>

const char* WIFI_NAME = "your-wifi";
const char* WIFI_PASS = "your-password";

// IN1=14, IN2=27, IN3=26, IN4=25 (library needs the order 1,3,2,4)
Stepper motor(2048, 14, 26, 27, 25);

String patients[10];
int patientCount = 0;

struct Slot {
  String medicine;
  int patient, pills, hour, minute, days;
  time_t start;                  // midnight of the first day
  long lastDay;                  // last day handled
};
Slot slots[33];
int current = 1;                 // compartment over the outlet hole

void setup() {
  Serial.begin(115200);
  motor.setSpeed(10);
  WiFi.begin(WIFI_NAME, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  configTime(19800, 0, "pool.ntp.org");   // India time, UTC+5:30
  Serial.println("Dispenser ready. Keep compartment 1 over the hole.");
}

void rotateTo(int n) {
  int move = (n - current + 32) % 32;
  motor.step(move * 64);         // 2048 steps / 32 compartments
  current = n;
}

void checkSchedule() {
  struct tm t;
  if (!getLocalTime(&t)) return;
  time_t now = mktime(&t);
  int minutesNow = t.tm_hour * 60 + t.tm_min;

  for (int i = 1; i <= 32; i++) {
    Slot &s = slots[i];
    if (s.days == 0 || now < s.start) continue;
    long day = (now - s.start) / 86400;
    int late = minutesNow - (s.hour * 60 + s.minute);
    if (day >= s.days || day <= s.lastDay || late < 0) continue;

    s.lastDay = day;
    if (late > 5 || s.pills == 0) {
      Serial.printf("MISSED,%s,%s,%d\n", patients[s.patient - 1].c_str(), s.medicine.c_str(), i);
      continue;
    }
    rotateTo(i);
    s.pills--;
    Serial.printf("OUTPUT,%s,%s,%d,%d\n", patients[s.patient - 1].c_str(), s.medicine.c_str(), i, s.pills);
  }
}

void readCommand() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  int n, p, qty, y, mo, d, h, m, days;
  char name[21];

  if (sscanf(cmd.c_str(), "PATIENT %20[^\n]", name) == 1 && patientCount < 10) {
    patients[patientCount++] = name;
    Serial.printf("Patient %d: %s\n", patientCount, name);
  }
  else if (sscanf(cmd.c_str(), "ADD %d %d %d %d-%d-%d %d:%d %d %20[^\n]",
                  &n, &p, &qty, &y, &mo, &d, &h, &m, &days, name) == 10
           && n >= 1 && n <= 32 && p >= 1 && p <= patientCount
           && qty > 0 && days > 0 && h >= 0 && h < 24 && m >= 0 && m < 60) {
    if (slots[n].pills > 0) {
      Serial.println("ERROR: compartment is in use");
      return;
    }
    struct tm s = {};
    s.tm_year = y - 1900;
    s.tm_mon = mo - 1;
    s.tm_mday = d;
    slots[n] = { name, p, qty, h, m, days, mktime(&s), -1 };
    Serial.printf("INPUT,%s,%s,%d,%d\n", patients[p - 1].c_str(), name, n, qty);
  }
  else if (cmd == "LIST") {
    for (int i = 1; i <= 32; i++)
      if (slots[i].days > 0)
        Serial.printf("%d: %s for %s, %02d:%02d, %d pills\n", i, slots[i].medicine.c_str(),
                      patients[slots[i].patient - 1].c_str(), slots[i].hour, slots[i].minute, slots[i].pills);
  }
  else {
    Serial.println("ERROR: unknown command");
  }
}

void loop() {
  readCommand();
  checkSchedule();
  delay(200);
}
