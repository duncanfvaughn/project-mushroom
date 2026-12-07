/*
 * Project Mushroom — Phase 1 MVP, OLED version (REDESIGNED Dec 6, 2026)
 * Mario Kart bike computer for a 20" kids' bike.
 *
 * The 2.8" TFT version stays untouched in firmware/phase1-mvp/.
 * This is the bench-test version for the kit's 0.96" SSD1306 OLED
 * (128x64, I2C) — top 16 rows are yellow on this panel, the rest blue.
 *
 * Layout:
 *   Yellow band (top): speed, big, left — mushroom count, big, right.
 *   Blue area: distance + top speed, progress bar to the next mushroom,
 *   total revs.
 *
 * Rules (no coins, no item box, no random rolls):
 *   - Every MUSHROOM_EVERY_REVS wheel revs earns 1 mushroom.
 *   - Button (GPIO 26) = BOOST: spends 1 mushroom, plays the boost
 *     animation + sound. With 0 mushrooms it beeps low and says NO MUSHROOM.
 *   - Mushroom count is saved to flash, so it survives power-off.
 *
 * Platform: ESP32 + Arduino, standard ESP32-WROOM dev board (Elegoo kit).
 *
 * Libraries to install (Arduino IDE Library Manager):
 *   - Adafruit SSD1306
 *   - Adafruit GFX Library
 *
 * Wiring (standard ESP32 dev board):
 *   - OLED:   VCC -> 3V3, GND -> GND, SDA -> GPIO 21, SCL -> GPIO 22
 *   - Hall sensor (when it arrives): VCC -> 3V3, GND -> GND, OUT -> GPIO 27
 *   - Button: one side -> GPIO 26, other side -> GND (uses internal pull-up)
 *   - Buzzer: + -> GPIO 25, - -> GND (use the PASSIVE buzzer — the one with
 *             the green circuit board visible underneath; the active one
 *             cannot play tones)
 *   - Magnet: one small magnet on a spoke, passing within ~5 mm of the sensor
 *
 * BENCH TEST without the Hall sensor: tap a jumper wire from GPIO 27 to
 * GND, or wire a spare button there — each tap is one wheel revolution.
 * (Don't hold it down; the 30 ms debounce ignores taps closer than that.)
 *
 * SOUND CHECK: the sketch plays two beeps on startup. If you hear nothing,
 * the buzzer or its wiring is the problem, not the sketch — check the
 * passive buzzer and that + is on GPIO 25, - on GND, both seated firmly.
 *
 * BEFORE FIRST RIDE: measure the wheel circumference with the roll-out method
 * (mark the tire, roll one full turn, measure) and set WHEEL_CIRCUMFERENCE_MM.
 * A 20" tire is roughly 1600 mm — measure, don't guess, or speed will be wrong.
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const uint8_t  HALL_PIN   = 27;    // Hall sensor output
const uint8_t  BUTTON_PIN = 26;    // BOOST button (to GND)
const uint8_t  BUZZER_PIN = 25;    // Buzzer +
const uint16_t WHEEL_CIRCUMFERENCE_MM = 1600; // <-- MEASURE THIS (roll-out method)
const unsigned long MUSHROOM_EVERY_REVS = 10; // <-- tune this: revs per mushroom
const unsigned long SPEED_TIMEOUT_MS = 2000;  // no pulse for this long = stopped
const unsigned long DEBOUNCE_MS = 30;         // ignore pulses closer than this

Preferences prefs;

volatile unsigned long pulseCount = 0;
volatile unsigned long lastPulseMicros = 0;
volatile unsigned long prevPulseMicros = 0;

float speedMph = 0;
float distanceM = 0;
float topSpeedMph = 0;
unsigned long mushrooms = 0;      // inventory, saved to flash
unsigned long totalRevs = 0;      // all wheel revs, saved to flash
unsigned long revsSinceMushroom = 0;
unsigned long lastShownSpeed10 = 9999;
unsigned long lastShownMushrooms = 9999;
unsigned long lastShownDist10 = 9999;
unsigned long lastShownTop10 = 9999;
unsigned long lastShownRevs = 9999;
unsigned long lastShownProgress = 9999;
unsigned long lastSaveMs = 0;
unsigned long lastButtonMs = 0;
bool screenDirty = false;

void IRAM_ATTR onWheelPulse() {
  unsigned long now = micros();
  if (now - lastPulseMicros < DEBOUNCE_MS * 1000UL) return; // bounce / noise
  prevPulseMicros = lastPulseMicros;
  lastPulseMicros = now;
  pulseCount++;
}

void mushroomSound() {
  tone(BUZZER_PIN, 988, 90);   // B5
  delay(95);
  tone(BUZZER_PIN, 1319, 350); // E6
}

void boostSound() {
  tone(BUZZER_PIN, 523, 100);  // C5
  delay(110);
  tone(BUZZER_PIN, 659, 100);  // E5
  delay(110);
  tone(BUZZER_PIN, 784, 100);  // G5
  delay(110);
  tone(BUZZER_PIN, 1047, 250); // C6
}

// Draw a little mushroom centered at (cx, cy), cap radius s.
// Monochrome: white cap with black spots, white stem, tiny black eyes.
void drawMushroom(int cx, int cy, int s) {
  display.fillCircle(cx, cy, s, SSD1306_WHITE);             // cap
  display.fillRect(cx - s, cy, 2 * s, s, SSD1306_BLACK);    // flatten cap bottom
  display.fillRect(cx - s / 2, cy, s, s + 4, SSD1306_WHITE); // stem
  // spots on the cap
  display.fillCircle(cx - s / 2, cy - s / 2, 2, SSD1306_BLACK);
  display.fillCircle(cx + s / 2, cy - s / 2, 2, SSD1306_BLACK);
  display.fillCircle(cx, cy - (s * 3) / 4, 2, SSD1306_BLACK);
  // eyes on the stem
  display.fillCircle(cx - s / 4, cy + s / 3, 2, SSD1306_BLACK);
  display.fillCircle(cx + s / 4, cy + s / 3, 2, SSD1306_BLACK);
}

// Small mushroom icon, 12 wide x ~14 tall, top-left corner at (x, y).
void drawSmallMushroom(int x, int y) {
  display.fillCircle(x + 6, y + 5, 6, SSD1306_WHITE);   // cap
  display.fillRect(x, y + 5, 12, 6, SSD1306_BLACK);     // flatten cap bottom
  display.fillRect(x + 3, y + 5, 6, 8, SSD1306_WHITE);  // stem
  display.fillCircle(x + 6, y + 2, 1, SSD1306_BLACK);   // spot
}

void drawStatic() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  screenDirty = true;
}

// Yellow band: speed big on the left, mushroom count big on the right.
// Both are size 2, 16 px tall — they fill the yellow band exactly.
void drawTop() {
  unsigned long s10 = (unsigned long)(speedMph * 10);
  if (s10 == lastShownSpeed10 && mushrooms == lastShownMushrooms) return;
  lastShownSpeed10 = s10;
  lastShownMushrooms = mushrooms;
  display.fillRect(0, 0, 128, 16, SSD1306_BLACK);
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(speedMph, 1);
  // mushroom count, right-aligned, with a small icon to its left
  String count = String(mushrooms);
  int numW = count.length() * 12;
  int numX = 128 - numW;
  drawSmallMushroom(numX - 4 - 12, 1);
  display.setCursor(numX, 0);
  display.print(count);
  screenDirty = true;
}

void drawDistTop() {
  unsigned long d10 = (unsigned long)(distanceM / 1609.34 * 10);
  unsigned long top10 = (unsigned long)(topSpeedMph * 10);
  if (d10 == lastShownDist10 && top10 == lastShownTop10) return;
  lastShownDist10 = d10;
  lastShownTop10 = top10;
  display.fillRect(0, 20, 128, 8, SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.print("DIST ");
  display.print(distanceM / 1609.34, 1);
  display.print(" mi");
  display.setCursor(76, 20);
  display.print("TOP ");
  display.print(topSpeedMph, 0);
  screenDirty = true;
}

void drawProgress() {
  if (revsSinceMushroom == lastShownProgress) return;
  lastShownProgress = revsSinceMushroom;
  display.fillRect(0, 32, 128, 8, SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(0, 32);
  display.print("NEXT MUSHROOM");
  display.drawRect(0, 42, 128, 10, SSD1306_WHITE);
  display.fillRect(1, 43, 126, 8, SSD1306_BLACK);
  int w = (int)(revsSinceMushroom * 126 / MUSHROOM_EVERY_REVS);
  if (w > 0) display.fillRect(1, 43, w, 8, SSD1306_WHITE);
  screenDirty = true;
}

void drawRevs() {
  if (totalRevs == lastShownRevs) return;
  lastShownRevs = totalRevs;
  display.fillRect(0, 56, 128, 8, SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print("REVS ");
  display.print(totalRevs);
  screenDirty = true;
}

void redrawAll() {
  lastShownSpeed10 = 9999;
  lastShownMushrooms = 9999;
  lastShownDist10 = 9999;
  lastShownTop10 = 9999;
  lastShownRevs = 9999;
  lastShownProgress = 9999;
  drawStatic();
  drawTop();
  drawDistTop();
  drawProgress();
  drawRevs();
}

// Mushroom pop-up when one is earned (~800 ms): grows in, hops, holds.
void mushroomAnimation() {
  const int cx = 64;
  const int frames[][2] = { {8, 30}, {14, 29}, {20, 28}, {20, 24}, {20, 28} };
  for (int i = 0; i < 5; i++) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    drawMushroom(cx, frames[i][1], frames[i][0]);
    display.setTextSize(1);
    display.setCursor(37, 56);
    display.print("MUSHROOM!");
    display.display();
    delay(i < 3 ? 120 : 200);
  }
  redrawAll();
}

// Boost animation when the button is pressed (~1.3 s): big mushroom
// with BOOST! and a few screen flashes, then the normal screen returns.
void boostAnimation() {
  for (int i = 0; i < 3; i++) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    drawMushroom(64, 22, 20);
    display.setTextSize(2);
    display.setCursor(28, 48);
    display.print("BOOST!");
    display.display();
    display.invertDisplay(true);
    delay(120);
    display.invertDisplay(false);
    delay(200);
  }
  redrawAll();
}

// Brief flash when BOOST is pressed with no mushrooms to spend.
void noMushroomFlash() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(31, 28);
  display.print("NO MUSHROOM");
  display.display();
  delay(1200);
  redrawAll();
}

void saveTotals() {
  prefs.putULong("dist_mm", (unsigned long)(distanceM * 1000));
  prefs.putULong("shrooms", mushrooms);
  prefs.putULong("revs", totalRevs);
  prefs.putFloat("top", topSpeedMph);
}

void setup() {
  Serial.begin(115200);
  pinMode(HALL_PIN, INPUT_PULLUP);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(HALL_PIN), onWheelPulse, FALLING);

  prefs.begin("mushroom", false);
  distanceM = prefs.getULong("dist_mm", 0) / 1000.0;
  mushrooms = prefs.getULong("shrooms", 0);
  totalRevs = prefs.getULong("revs", 0);
  topSpeedMph = prefs.getFloat("top", 0);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found - check SDA/SCL wiring (21/22) and 3V3/GND");
    for (;;) ;
  }
  redrawAll();
  if (screenDirty) {
    display.display();
    screenDirty = false;
  }
  // Buzzer check: two beeps on startup. Silence here means the buzzer
  // or its wiring is the problem, not the sketch.
  tone(BUZZER_PIN, 880, 100);
  delay(150);
  tone(BUZZER_PIN, 880, 100);
  Serial.println("Project Mushroom running - 2 startup beeps should have sounded");
  lastSaveMs = millis();
}

void loop() {
  unsigned long nowMs = millis();

  // --- Speed from time between the last two pulses ---
  noInterrupts();
  unsigned long lastPulse = lastPulseMicros;
  unsigned long prevPulse = prevPulseMicros;
  unsigned long pulses = pulseCount;
  interrupts();

  if (lastPulse != 0) {
    unsigned long lastPulseMs = lastPulse / 1000UL;
    if (nowMs - lastPulseMs > SPEED_TIMEOUT_MS) {
      speedMph = 0; // stopped
    } else if (prevPulse != 0 && lastPulse > prevPulse) {
      float revSeconds = (lastPulse - prevPulse) / 1000000.0;
      float wheelM = WHEEL_CIRCUMFERENCE_MM / 1000.0;
      speedMph = (wheelM / revSeconds) * 2.23694;
    }
  }

  // --- Distance + mushrooms from pulse count ---
  static unsigned long seenPulses = 0;
  if (pulses != seenPulses) {
    unsigned long newPulses = pulses - seenPulses;
    seenPulses = pulses;
    totalRevs += newPulses;
    revsSinceMushroom += newPulses;
    distanceM += newPulses * (WHEEL_CIRCUMFERENCE_MM / 1000.0);
    if (revsSinceMushroom >= MUSHROOM_EVERY_REVS) {
      revsSinceMushroom -= MUSHROOM_EVERY_REVS;
      mushrooms++;
      Serial.print("Mushroom earned! Total: ");
      Serial.println(mushrooms);
      mushroomSound();
      mushroomAnimation();
      saveTotals();
    }
  }

  if (speedMph > topSpeedMph) topSpeedMph = speedMph;

  // --- BOOST button: fires once per press (not while held) ---
  // Spends 1 mushroom and plays the boost; empty press flashes NO MUSHROOM.
  static bool prevButtonHigh = true;
  bool buttonLow = digitalRead(BUTTON_PIN) == LOW;
  if (buttonLow && prevButtonHigh && nowMs - lastButtonMs > 300) {
    lastButtonMs = nowMs;
    if (mushrooms > 0) {
      mushrooms--;
      Serial.print("BOOST! Mushrooms left: ");
      Serial.println(mushrooms);
      saveTotals();
      boostSound();
      boostAnimation();
    } else {
      Serial.println("Boost pressed but no mushrooms - earn 1 per 10 revs");
      tone(BUZZER_PIN, 220, 250);
      noMushroomFlash();
    }
  }
  prevButtonHigh = !buttonLow;

  // --- Display refresh (fields only redraw when changed) ---
  drawTop();
  drawDistTop();
  drawProgress();
  drawRevs();
  if (screenDirty) {
    display.display();
    screenDirty = false;
  }

  // --- Save totals every 30 s so a dead battery doesn't lose the ride ---
  if (nowMs - lastSaveMs > 30000UL) {
    lastSaveMs = nowMs;
    saveTotals();
  }

  delay(100);
}
