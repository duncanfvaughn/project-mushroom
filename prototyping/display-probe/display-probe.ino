// 7-Segment Display Probe — find out what YOUR display's pins do
// (Project Mushroom)
//
// The coin counter shows 8.8.8.8, which means either the sketch on the
// board isn't the fixed one, the button is stuck, or the display's
// pinout isn't the 5641 layout the coin sketch assumes. This probe
// settles the display question in 12 seconds: it doesn't use the
// button or the buzzer at all.
//
// Upload it, open Tools > Serial Monitor (9600 baud), and watch the
// display. The Serial Monitor prints what SHOULD be lighting up.
// Tell Muse what ACTUALLY lights up, in order.
//
//   Part 1 (8 seconds): one segment at a time on the leftmost digit:
//     a (top) -> b (upper right) -> c (lower right) -> d (bottom)
//     -> e (lower left) -> f (upper left) -> g (middle) -> dp (dot)
//   Part 2 (4 seconds): a full "8" on each digit, left to right.
//
// If NOTHING lights at all, the polarity is flipped: change
// COMMON_CATHODE below from 1 to 0 (or 0 to 1) and re-upload.
// Keep this setting the same as the coin counter sketch.

// Same wiring and polarity setting as coin-counter-demo-uno.ino:
//   Segments (each through a 220 ohm resistor):
//     display pin 11 (A) -> D4, pin 7 (B) -> D5, pin 4 (C) -> D6,
//     pin 2 (D) -> D7, pin 1 (E) -> D8, pin 10 (F) -> D9,
//     pin 5 (G) -> D10, pin 3 (DP) -> D11
//   Digit commons (direct wire, no resistor):
//     display pin 12 (Digit 1) -> A0, pin 9 (Digit 2) -> A1,
//     pin 8 (Digit 3) -> A2, pin 6 (Digit 4) -> A3
#define COMMON_CATHODE 0

const uint8_t SEG_PINS[8] = {4, 5, 6, 7, 8, 9, 10, 11};  // a b c d e f g dp
const uint8_t DIGIT_PINS[4] = {A0, A1, A2, A3};            // digits 1-4
const char *SEG_NAMES[8] = {"a (top)", "b (upper right)", "c (lower right)",
  "d (bottom)", "e (lower left)", "f (upper left)", "g (middle)", "dp (dot)"};

uint8_t segOn()  { return COMMON_CATHODE ? HIGH : LOW; }
uint8_t segOff() { return COMMON_CATHODE ? LOW : HIGH; }
uint8_t digOn()  { return COMMON_CATHODE ? LOW : HIGH; }
uint8_t digOff() { return COMMON_CATHODE ? HIGH : LOW; }

void setup() {
  for (uint8_t i = 0; i < 8; i++) pinMode(SEG_PINS[i], OUTPUT);
  for (uint8_t i = 0; i < 4; i++) pinMode(DIGIT_PINS[i], OUTPUT);
  Serial.begin(9600);
  Serial.println("DISPLAY PROBE — watch the display, compare with this list");
}

void allOff() {
  for (uint8_t i = 0; i < 4; i++) digitalWrite(DIGIT_PINS[i], digOff());
  for (uint8_t i = 0; i < 8; i++) digitalWrite(SEG_PINS[i], segOff());
}

void loop() {
  // Part 1: one segment at a time on digit 1 (leftmost)
  for (uint8_t s = 0; s < 8; s++) {
    allOff();
    digitalWrite(SEG_PINS[s], segOn());
    digitalWrite(DIGIT_PINS[0], digOn());
    Serial.print("Segment should be: ");
    Serial.println(SEG_NAMES[s]);
    delay(1000);
  }
  // Part 2: a full "8" on each digit, left to right
  for (uint8_t d = 0; d < 4; d++) {
    allOff();
    for (uint8_t s = 0; s < 8; s++) digitalWrite(SEG_PINS[s], segOn());
    digitalWrite(DIGIT_PINS[d], digOn());
    Serial.print("Digit should be: ");
    Serial.println(d + 1);
    delay(1000);
  }
}
