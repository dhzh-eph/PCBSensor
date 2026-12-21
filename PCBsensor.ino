#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "MAX30105.h"
#include "heartRate.h"

// ---- Display ----
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64          // change to 64 if your OLED is 128x64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C        // try 0x3D if the display stays blank
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---- Pins from your schematic ----
const uint8_t BTN_SCREEN = 2;
const uint8_t BTN_LED    = 3;
const uint8_t BTN_RESET  = 4;
const uint8_t LED_PIN    = 12;
const bool BTN_ACTIVE_LOW = true;  // false if buttons connect to 5V

// ---- Sensor ----
MAX30105 particleSensor;
const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float bpm = 0;
int bpmAvg = 0;
long irValue = 0, redValue = 0;

// ---- UI state ----
uint8_t screenMode = 0;            // 0 = BPM, 1 = raw, 2 = status
bool ledEnabled = true;
unsigned long ledOffAt = 0;

// ---- Button helper (debounced, edge-detected) ----
struct Button {
  uint8_t pin;
  bool lastState;
  unsigned long lastChange;
};
Button btns[3] = {
  {BTN_SCREEN, false, 0},
  {BTN_LED,    false, 0},
  {BTN_RESET,  false, 0}
};

bool pressed(Button &b) {
  bool raw = digitalRead(b.pin);
  bool down = BTN_ACTIVE_LOW ? !raw : raw;
  if (down != b.lastState && millis() - b.lastChange > 30) {
    b.lastChange = millis();
    b.lastState = down;
    return down;                   // true only on the press edge
  }
  return false;
}

void resetBpm() {
  for (byte i = 0; i < RATE_SIZE; i++) rates[i] = 0;
  rateSpot = 0; bpmAvg = 0; bpm = 0;
}

void setup() {
  Serial.begin(9600);
  Wire.begin();
  Wire.setClock(400000);

  pinMode(LED_PIN, OUTPUT);
  uint8_t mode = BTN_ACTIVE_LOW ? INPUT_PULLUP : INPUT;
  pinMode(BTN_SCREEN, mode);
  pinMode(BTN_LED, mode);
  pinMode(BTN_RESET, mode);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 not found"));
    for (;;);
  }
  display.clearDisplay();
  display.display();

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("MAX30102 not found"));
    display.display();
    for (;;);
  }
  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeGreen(0);
}

void loop() {
  // 1. Read sensor (poll every pass: INT pin isn't connected)
  irValue  = particleSensor.getIR();
  redValue = particleSensor.getRed();
  Serial.println(irValue);
  
  bool fingerOn = irValue > 50000;
  if (fingerOn && checkForBeat(irValue)) {
    long delta = millis() - lastBeat;
    lastBeat = millis();
    bpm = 60 / (delta / 1000.0);
    if (bpm > 20 && bpm < 255) {
      rates[rateSpot++] = (byte)bpm;
      rateSpot %= RATE_SIZE;
      int sum = 0;
      for (byte i = 0; i < RATE_SIZE; i++) sum += rates[i];
      bpmAvg = sum / RATE_SIZE;
    }
    if (ledEnabled) {              // blink LED on each beat
      digitalWrite(LED_PIN, HIGH);
      ledOffAt = millis() + 60;
    }
  }
  if (digitalRead(LED_PIN) && millis() > ledOffAt) digitalWrite(LED_PIN, LOW);

  // 2. Buttons
  if (pressed(btns[0])) screenMode = (screenMode + 1) % 3;
  if (pressed(btns[1])) { ledEnabled = !ledEnabled; digitalWrite(LED_PIN, LOW); }
  if (pressed(btns[2])) resetBpm();

  // 3. Display (throttled so I2C time goes to the sensor)
  static unsigned long lastDraw = 0;
  if (millis() - lastDraw >= 200) {
    lastDraw = millis();
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);

    if (!fingerOn) {
      display.println(F("Place finger"));
    } else if (screenMode == 0) {
      display.setTextSize(2);
      display.print(F("BPM "));
      display.println(bpmAvg);
    } else if (screenMode == 1) {
      display.print(F("IR:  ")); display.println(irValue);
      display.print(F("Red: ")); display.println(redValue);
    } else {
      display.print(F("LED: ")); display.println(ledEnabled ? F("on") : F("off"));
      display.print(F("Raw BPM: ")); display.println((int)bpm);
    }
    display.display();
  }
}
