#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "MAX30105.h" // using MAX30102, works with the same library
#include "heartRate.h"

// ---- Display ----
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C        // try 0x3D if the display stays blank
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---- Pins from schematic ----
const uint8_t BTN_SCREEN = 2;
const uint8_t BTN_LED    = 3;
const uint8_t BTN_RESET  = 4;
const uint8_t LED_PIN    = 12;
const bool BTN_ACTIVE_LOW = true;

// ---- Sensor / BPM ----
MAX30105 particleSensor;
const byte RATE_SIZE = 5;          // median window (keep odd)
byte rates[RATE_SIZE];
byte rateSpot = 0;
byte rateCount = 0;

float bpm = 0;
int bpmAvg = 0;
long irValue = 0, redValue = 0;    // <-- was missing
bool haveLastBeat = false;
bool fingerOn = false;

unsigned long sampleCount = 0;     // +1 per FIFO sample
unsigned long lastBeatSample = 0;
unsigned long lastAccepted = 0;    // millis() of last accepted beat

const unsigned int SAMPLE_MS  = 10; // 400 Hz / 4 avg = 100 Hz
const unsigned int REFRACTORY = 30; // samples (300 ms) between beats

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

int medianRate() {
  byte tmp[RATE_SIZE];             // <-- fixed capitalization
  for (byte i = 0; i < rateCount; i++) tmp[i] = rates[i];
  for (byte i = 1; i < rateCount; i++) {   // insertion sort
    byte k = tmp[i]; int j = i - 1;
    while (j >= 0 && tmp[j] > k) { tmp[j + 1] = tmp[j]; j--; }
    tmp[j + 1] = k;
  }
  return tmp[rateCount / 2];
}

void resetBpm() {
  rateSpot = 0; rateCount = 0;
  bpmAvg = 0; bpm = 0;
  haveLastBeat = false;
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
  // brightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange
  particleSensor.setup(0x1F, 4, 2, 400, 411, 4096);
}

void loop() {
  // 1. Read sensor: process every new sample exactly once
  particleSensor.check();
  while (particleSensor.available()) {
    irValue  = particleSensor.getFIFOIR();
    redValue = particleSensor.getFIFORed();
    particleSensor.nextSample();
    sampleCount++;

    fingerOn = irValue > 50000;
    if (!fingerOn) {
      if (bpmAvg != 0 || haveLastBeat) resetBpm();
      continue;
    }

    if (checkForBeat(irValue)) {
      if (!haveLastBeat) {
        lastBeatSample = sampleCount;
        haveLastBeat = true;
      } else if (sampleCount - lastBeatSample >= REFRACTORY) {
        unsigned long ms = (sampleCount - lastBeatSample) * SAMPLE_MS;
        lastBeatSample = sampleCount;
        float rate = 60000.0 / ms;

        if (rate >= 40 && rate <= 180) {
          bpm = rate;
          rates[rateSpot] = (byte)rate;
          rateSpot = (rateSpot + 1) % RATE_SIZE;
          if (rateCount < RATE_SIZE) rateCount++;
          if (rateCount >= 3) bpmAvg = medianRate();
          lastAccepted = millis();
        }

        if (ledEnabled) {
          digitalWrite(LED_PIN, HIGH);
          ledOffAt = millis() + 60;
        }
      }
    }
  }                                 // end of while (available)

  if (digitalRead(LED_PIN) && millis() > ledOffAt) digitalWrite(LED_PIN, LOW);

  // No accepted beat for 4 s: clear the stale reading
  if (bpmAvg != 0 && millis() - lastAccepted > 4000) resetBpm();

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