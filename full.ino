#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET   -1
#define SCREEN_ADDR  0x3C

#define OLED_SDA   8
#define OLED_SCL   9
#define PIN_SWITCH 4
#define PIN_VBAT   0

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

int animMode = 0;
int eyeOffsetX = 0;

bool isBlinking = false;
bool wasScreenOff = false;

unsigned long lastBlink = 0;
unsigned long lastLook = 0;
unsigned long lastModeSwitch = 0;
unsigned long lookInterval = 2200;
unsigned long modeInterval = 5000;

int getBatteryPercent() {
  uint32_t mvSum = 0;
  for (int i = 0; i < 16; i++) {
    mvSum += analogReadMilliVolts(PIN_VBAT);
  }
  float volts = (2.0f * (mvSum / 16.0f)) / 1000.0f;
  int pct = (int)((volts - 3.2f) / (4.2f - 3.2f) * 100.0f);
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return pct;
}

void drawBatteryIndicator() {
  int pct = getBatteryPercent();
  display.drawRect(104, 2, 20, 9, SSD1306_WHITE);
  display.fillRect(124, 4, 2, 5, SSD1306_WHITE);
  int fillW = map(pct, 0, 100, 0, 16);
  if (fillW > 0) {
    display.fillRect(106, 4, fillW, 5, SSD1306_WHITE);
  }
}

void drawEyes() {
  display.clearDisplay();

  int leftEyeX  = 38 + eyeOffsetX;
  int rightEyeX = 74 + eyeOffsetX;
  int eyeY      = 18;
  int eyeW      = 16;
  int eyeH      = 26;

  if (isBlinking) {
    display.fillRect(leftEyeX, eyeY + eyeH / 2 - 1, eyeW, 3, SSD1306_WHITE);
    display.fillRect(rightEyeX, eyeY + eyeH / 2 - 1, eyeW, 3, SSD1306_WHITE);
  } else if (animMode == 1) {
    display.fillRoundRect(leftEyeX, eyeY + 8, eyeW, 14, 3, SSD1306_WHITE);
    display.fillRoundRect(rightEyeX, eyeY + 8, eyeW, 14, 3, SSD1306_WHITE);
    display.fillRect(leftEyeX - 1, eyeY + 6, eyeW + 2, 6, SSD1306_BLACK);
    display.fillRect(rightEyeX - 1, eyeY + 6, eyeW + 2, 6, SSD1306_BLACK);
    display.fillCircle(leftEyeX + 8 + (eyeOffsetX / 3), eyeY + 15, 2, SSD1306_BLACK);
    display.fillCircle(rightEyeX + 8 + (eyeOffsetX / 3), eyeY + 15, 2, SSD1306_BLACK);
    display.drawLine(56, 49, 72, 49, SSD1306_WHITE);
  } else {
    display.fillRoundRect(leftEyeX, eyeY, eyeW, eyeH, 5, SSD1306_WHITE);
    display.fillRoundRect(rightEyeX, eyeY, eyeW, eyeH, 5, SSD1306_WHITE);
    display.fillCircle(64 + eyeOffsetX, 52, 3, SSD1306_WHITE);
  }

  drawBatteryIndicator();
  display.display();
}

void setup() {
  pinMode(PIN_SWITCH, INPUT_PULLUP);
  randomSeed(analogRead(PIN_VBAT) + micros());

  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDR)) {
    while (true) {
      delay(100);
    }
  }

  unsigned long startMs = millis();
  lastBlink = startMs;
  lastLook = startMs;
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
    lastLook = nowOn;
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

  if (now - lastLook >= lookInterval) {
    int choices[3] = {-10, 0, 10};
    int nextOffset = choices[random(0, 3)];
    if (nextOffset == eyeOffsetX) {
      nextOffset = (eyeOffsetX == 0) ? -10 : 0;
    }
    eyeOffsetX = nextOffset;
    lastLook = now;
    lookInterval = random(1400, 3200);
  }

  if (!isBlinking && now - lastBlink > 3000) {
    isBlinking = true;
    lastBlink = now;
  } else if (isBlinking && now - lastBlink > 140) {
    isBlinking = false;
    lastBlink = now;
  }

  drawEyes();
  delay(25);
}