#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RTClib.h>

#define SCREEN_WIDTH 64
#define SCREEN_HEIGHT 32
#define OLED_ADDR 0x3C
#define SDA_PIN 21
#define SCL_PIN 20

#define LED_GREEN 2
#define LED_YELLOW 3
#define LED_RED 8

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
RTC_DS3231 rtc;

unsigned long ledTimer = 0;
int ledStep = 0;
int lastDisplayedSecond = -1;

char serialBuffer[64];
uint8_t serialPosition = 0;

bool isLeapYear(int year) {
  return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) {
  const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month == 2 && isLeapYear(year)) {
    return 29;
  }
  return days[month - 1];
}

bool isValidDateTime(int year, int month, int day, int hour, int minute, int second) {
  if (year < 2000 || year > 2099 || month < 1 || month > 12 ||
      hour < 0 || hour > 23 || minute < 0 || minute > 59 ||
      second < 0 || second > 59) {
    return false;
  }
  return day >= 1 && day <= daysInMonth(year, month);
}

void printDateTime(const DateTime &dateTime) {
  Serial.printf("%04d-%02d-%02d %02d:%02d:%02d\n",
                dateTime.year(), dateTime.month(), dateTime.day(),
                dateTime.hour(), dateTime.minute(), dateTime.second());
}

void printHelp() {
  Serial.println("Commandes :");
  Serial.println("  SET AAAA MM JJ HH nn ss");
  Serial.println("  GET");
  Serial.println("  HELP");
  Serial.println("Exemple : SET 2025 06 18 21 45 00");
}

void handleSerial() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\r') {
      continue;
    }
    if (c == '\n') {
      serialBuffer[serialPosition] = '\0';
      if (serialPosition > 0) {
        if (strncmp(serialBuffer, "SET ", 4) == 0) {
          int year, month, day, hour, minute, second;
          int fields = sscanf(serialBuffer + 4, "%d %d %d %d %d %d",
                              &year, &month, &day, &hour, &minute, &second);
          if (fields == 6 && isValidDateTime(year, month, day, hour, minute, second)) {
            rtc.adjust(DateTime(year, month, day, hour, minute, second));
            lastDisplayedSecond = -1;
            Serial.println("HEURE REGLEE :");
            printDateTime(rtc.now());
          } else {
            Serial.println("DATE OU HEURE INVALIDE. EX: SET 2025 06 18 21 45 00");
          }
        } else if (strcmp(serialBuffer, "GET") == 0) {
          printDateTime(rtc.now());
        } else if (strcmp(serialBuffer, "HELP") == 0) {
          printHelp();
        } else {
          Serial.println("COMMANDE INCONNUE. TAPEZ HELP.");
        }
      }
      serialPosition = 0;
    } else if (serialPosition < sizeof(serialBuffer) - 1) {
      serialBuffer[serialPosition++] = c;
    } else {
      serialPosition = 0;
      Serial.println("COMMANDE TROP LONGUE.");
    }
  }
}

void drawClock(const DateTime &now) {
  char digits[3];
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);

  snprintf(digits, sizeof(digits), "%02d", now.hour());
  display.setCursor(4, 8);
  display.print(digits);

  display.drawLine(0, 32, display.width() - 1, 32, SSD1306_WHITE);

  snprintf(digits, sizeof(digits), "%02d", now.minute());
  display.setCursor(4, 40);
  display.print(digits);

  display.setTextSize(1);
  display.setCursor(4, 56);
  display.print("S:");
  snprintf(digits, sizeof(digits), "%02d", now.second());
  display.print(digits);

  display.display();
}

void ledPattern() {
  unsigned long now = millis();

  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_RED, LOW);

  switch (ledStep) {
    case 0:
      digitalWrite(LED_YELLOW, HIGH);
      digitalWrite(LED_RED, HIGH);
      if (now - ledTimer >= 20) {
        ledTimer = now;
        ledStep = 1;
      }
      break;
    case 1:
      if (now - ledTimer >= 60) {
        ledTimer = now;
        ledStep = 2;
      }
      break;
    case 2:
      digitalWrite(LED_YELLOW, HIGH);
      digitalWrite(LED_RED, HIGH);
      if (now - ledTimer >= 20) {
        ledTimer = now;
        ledStep = 3;
      }
      break;
    case 3:
      if (now - ledTimer >= 100) {
        ledTimer = now;
        ledStep = 4;
      }
      break;
    case 4:
      digitalWrite(LED_GREEN, HIGH);
      if (now - ledTimer >= 20) {
        ledTimer = now;
        ledStep = 5;
      }
      break;
    case 5:
      if (now - ledTimer >= 1000) {
        ledTimer = now;
        ledStep = 0;
      }
      break;
  }
}

void showFatalError(const char *message) {
  Serial.println(message);
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("VOYAGER CLOCK");
  display.println(message);
  display.display();
  while (true) {
    delay(1000);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED, OUTPUT);

  Wire.begin(SDA_PIN, SCL_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED introuvable !");
    while (true) {
      delay(1000);
    }
  }
  display.setRotation(1);
  display.setTextColor(SSD1306_WHITE);

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("VOYAGER CLOCK");
  display.println("DS3231");
  display.display();

  if (!rtc.begin()) {
    showFatalError("DS3231 absent");
  }

  delay(1000);
  if (rtc.lostPower()) {
    Serial.println("Heure a regler via le moniteur serie.");
  } else {
    Serial.print("Heure actuelle : ");
    printDateTime(rtc.now());
  }
  printHelp();
}

void loop() {
  handleSerial();

  DateTime now = rtc.now();
  if (now.second() != lastDisplayedSecond) {
    lastDisplayedSecond = now.second();
    drawClock(now);
  }

  ledPattern();
}
