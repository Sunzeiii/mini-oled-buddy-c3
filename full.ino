#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include "esp_bt.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET   -1
#define SCREEN_ADDR  0x3C

#define OLED_SDA   8
#define OLED_SCL   9
#define PIN_SWITCH 4   

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

int animMode = 0;      
float currentEyeX = 0.0f;
int targetEyeX    = 0;

bool isBlinking   = false;
bool wasScreenOff = false;

unsigned long lastBlink      = 0;
unsigned long lastLookPick   = 0;
unsigned long lastStepMove   = 0;
unsigned long lastModeSwitch = 0;

unsigned long lookHoldDuration = 1800;
unsigned long stepInterval     = 8;
unsigned long modeInterval     = 5000;

void drawEyes() {
  display.clearDisplay();

  int eyeOffsetX = (int)round(currentEyeX);
  int leftEyeX   = 38 + eyeOffsetX;
  int rightEyeX  = 74 + eyeOffsetX;
  int eyeY       = 18;
  int eyeW       = 16;
  int eyeH       = 26;

  if (isBlinking) {
    display.fillRect(leftEyeX, eyeY + eyeH / 2 - 1, eyeW, 3, SSD1306_WHITE);
    display.fillRect(rightEyeX, eyeY + eyeH / 2 - 1, eyeW, 3, SSD1306_WHITE);
  } else if (animMode == 1) {
    display.fillRoundRect(leftEyeX, eyeY + 8, eyeW, 14, 3, SSD1306_WHITE);
    display.fillRoundRect(rightEyeX, eyeY + 8, eyeW, 14, 3, SSD1306_WHITE);
    display.fillRect(leftEyeX - 1, eyeY + 6, eyeW + 2, 6, SSD1306_BLACK);
    display.fillRect(rightEyeX - 1, eyeY + 6, eyeW + 2, 6, SSD1306_BLACK);

    display.drawLine(56, 49, 72, 49, SSD1306_WHITE);
  } else {
    display.fillRoundRect(leftEyeX, eyeY, eyeW, eyeH, 5, SSD1306_WHITE);
    display.fillRoundRect(rightEyeX, eyeY, eyeW, eyeH, 5, SSD1306_WHITE);
    display.fillCircle(64 + eyeOffsetX, 52, 3, SSD1306_WHITE);
  }

  display.display();
}

void setup() {
  WiFi.mode(WIFI_OFF);
  esp_bt_controller_disable();

  pinMode(PIN_SWITCH, INPUT_PULLUP);
  randomSeed(micros());

  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDR)) {
    while (true) {
      delay(100);
    }
  }

  unsigned long startMs = millis();
  lastBlink = startMs;
  lastLookPick = startMs;
  lastStepMove = startMs;
  lastModeSwitch = startMs;

  display.clearDisplay();
  display.display();
}

void loop() {
  if (digitalRead(PIN_SWITCH) == LOW) {
    if (!wasScreenOff) {
      display.clearDisplay();
      display.display();
      display.ssd1306_command(SSD1306_DISPLAYOFF);
      wasScreenOff = true;
    }
    delay(50);
    return;
  }

  if (wasScreenOff) {
    display.ssd1306_command(SSD1306_DISPLAYON);
    unsigned long nowOn = millis();
    lastBlink = nowOn;
    lastLookPick = nowOn;
    lastStepMove = nowOn;
    lastModeSwitch = nowOn;
    isBlinking = false;
    wasScreenOff = false;
  }

  unsigned long now = millis();

  if (now - lastModeSwitch >= modeInterval) {
    animMode = (animMode == 0) ? 1 : 0;
    lastModeSwitch = now;
    modeInterval = (animMode == 1) ? random(2500, 4500) : random(4500, 8000);
  }

  int currentInt = (int)round(currentEyeX);
  if (currentInt != targetEyeX) {
    if (now - lastStepMove >= stepInterval) {
      if (currentInt < targetEyeX) {
        currentEyeX += 1.0f;
      } else {
        currentEyeX -= 1.0f;
      }
      lastStepMove = now;
      lastLookPick = now;
    }
  } else {
    if (now - lastLookPick >= lookHoldDuration) {
      int choices[3] = {-10, 0, 10};
      int nextTarget = choices[random(0, 3)];
      if (nextTarget == targetEyeX) {
        nextTarget = (targetEyeX == 0) ? -10 : 0;
      }
      targetEyeX = nextTarget;
      lastLookPick = now;
      lookHoldDuration = (animMode == 1) ? random(1600, 2800) : random(1100, 2400);
    }
  }

  if (!isBlinking && now - lastBlink > 3000) {
    isBlinking = true;
    lastBlink = now;
  } else if (isBlinking && now - lastBlink > 140) {
    isBlinking = false;
    lastBlink = now;
  }

  drawEyes();
  delay(15);
}