// Coin Counter Demo — Arduino Uno version, BARE 12-PIN 4-DIGIT DISPLAY
// (Project Mushroom)
// Press the button, earn a coin. The buzzer plays the coin ding, and the
// coin count shows on the 4-digit 7-segment display (0000-9999).
// Every 10 coins = ITEM BOX: fanfare + starburst light show on the display.
// The count also prints to the Serial Monitor.
//
// Parts: Arduino Uno, breadboard, jumper wires, 1 push button,
// 1 passive buzzer, 1 bare 12-pin 4-digit 7-segment display,
// 8x 220 ohm resistors (one on each segment wire — don't skip them,
// they protect the Uno).
//
// This is the DIRECT-DRIVE version: no driver chip, the Uno lights one
// digit at a time very fast (multiplexing) so all four look lit at once.
// The earlier TM1637 version of this sketch was replaced by this one.
//
// Wiring — display upright, decimal points at the bottom:
//   Bottom edge, left to right: pins 1..6. Top edge, left to right:
//   pins 12..7. (Pin numbering like a DIP chip.)
//   Segments (each through a 220 ohm resistor):
//     display pin 11 (A)  -> D4
//     display pin  7 (B)  -> D5
//     display pin  4 (C)  -> D6
//     display pin  2 (D)  -> D7
//     display pin  1 (E)  -> D8
//     display pin 10 (F)  -> D9
//     display pin  5 (G)  -> D10
//     display pin  3 (DP) -> D11
//   Digit commons (direct wire, no resistor):
//     display pin 12 (Digit 1, leftmost)  -> A0
//     display pin  9 (Digit 2)            -> A1
//     display pin  8 (Digit 3)            -> A2
//     display pin  6 (Digit 4, rightmost) -> A3
//   Button: one side -> D2, other side -> GND
//   Passive buzzer: + -> D3, - -> GND
//
// POLARITY — set this to match your display:
//   1 = common cathode (most Arduino tutorials)
//   0 = common anode   (Elegoo's 5641BH is common anode)
// If nothing lights up at all, flip this number and re-upload.
// The part number printed on the display helps: 5641AH is usually
// common cathode, 5641BH is usually common anode — but makers vary,
// so the flip test is the final word.
#define COMMON_CATHODE 0

const uint8_t BUTTON_PIN = 2;   // Uno digital pin 2
const uint8_t BUZZER_PIN = 3;   // Uno digital pin 3

const uint8_t SEG_PINS[8] = {4, 5, 6, 7, 8, 9, 10, 11};  // a b c d e f g dp
const uint8_t DIGIT_PINS[4] = {A0, A1, A2, A3};            // digits 1-4, left to right

// Segment patterns for 0-9. Bit 0 = a, 1 = b, 2 = c, 3 = d,
// bit 4 = e, 5 = f, 6 = g, 7 = dp.
const uint8_t DIGIT_CODE[10] = {
  0x3F,  // 0: a b c d e f
  0x06,  // 1: b c
  0x5B,  // 2: a b d e g
  0x4F,  // 3: a b c d g
  0x66,  // 4: b c f g
  0x6D,  // 5: a c d f g
  0x7D,  // 6: a c d e f g
  0x07,  // 7: a b c
  0x7F,  // 8: all
  0x6F   // 9: a b c d f g
};

int coins = 0;
bool lastButton = HIGH;
unsigned long lastPress = 0;
uint8_t currentDigit = 0;
unsigned long lastRefresh = 0;

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  for (uint8_t i = 0; i < 8; i++) pinMode(SEG_PINS[i], OUTPUT);
  for (uint8_t i = 0; i < 4; i++) pinMode(DIGIT_PINS[i], OUTPUT);
  allDigitsOff();
  Serial.begin(9600);
  Serial.println("MARIO KART COIN COUNTER");
  Serial.println("Press the button to earn coins!");
  Serial.print("COINS: ");
  Serial.println(coins);
}

void loop() {
  refreshDisplay();  // keep the display lit (multiplexing)
  bool pressed = (digitalRead(BUTTON_PIN) == LOW);
  // Edge detect + 150 ms debounce: one coin per press, no double-counts
  if (pressed && !lastButton && millis() - lastPress > 150) {
    lastPress = millis();
    coins++;
    if (coins > 9999) coins = 0;  // display only holds 4 digits
    coinDing();
    if (coins % 10 == 0) itemBox();
    Serial.print("COINS: ");
    Serial.println(coins);
  }
  lastButton = pressed;
}

// --- display helpers ---

uint8_t segOn()  { return COMMON_CATHODE ? HIGH : LOW; }
uint8_t segOff() { return COMMON_CATHODE ? LOW : HIGH; }
// Digit select is the OPPOSITE of the segments: a common-cathode digit
// turns on when its common pin is pulled LOW (it sinks the current),
// a common-anode digit when its common pin is driven HIGH.
uint8_t digOn()  { return COMMON_CATHODE ? LOW : HIGH; }
uint8_t digOff() { return COMMON_CATHODE ? HIGH : LOW; }

void allDigitsOff() {
  for (uint8_t i = 0; i < 4; i++) digitalWrite(DIGIT_PINS[i], digOff());
}

void showPattern(uint8_t digit, uint8_t pattern) {
  allDigitsOff();
  for (uint8_t s = 0; s < 8; s++) {
    digitalWrite(SEG_PINS[s], (pattern & (1 << s)) ? segOn() : segOff());
  }
  digitalWrite(DIGIT_PINS[digit], digOn());
}

// Light one digit of the coin count, cycling 0-3 so all four look lit.
void refreshDisplay() {
  if (millis() - lastRefresh < 4) return;
  lastRefresh = millis();
  int d[4] = {coins / 1000, (coins / 100) % 10, (coins / 10) % 10, coins % 10};
  showPattern(currentDigit, DIGIT_CODE[d[currentDigit]]);
  currentDigit = (currentDigit + 1) % 4;
}

// --- game ---

void coinDing() {
  tone(BUZZER_PIN, 988, 100);   // B5
  delay(110);
  tone(BUZZER_PIN, 1319, 200);  // E6
}

void itemBox() {
  allDigitsOff();
  tone(BUZZER_PIN, 523, 120); delay(130);  // C5
  tone(BUZZER_PIN, 659, 120); delay(130);  // E5
  tone(BUZZER_PIN, 784, 250); delay(260);  // G5
  Serial.println("*** ITEM BOX! ***");
  starburst();  // light show on the 7-segment display
}

// Starburst: a lit segment chases around each digit, offset per digit so
// the light sweeps across the whole display, then two full flashes.
void starburst() {
  // Segment bits: a=0x01 b=0x02 c=0x04 d=0x08 e=0x10 f=0x20 g=0x40
  const uint8_t spin[7] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40};
  for (uint8_t step = 0; step < 14; step++) {
    // Hold each chase frame ~50 ms, multiplexing the four digits.
    for (uint8_t rep = 0; rep < 6; rep++) {
      for (uint8_t d = 0; d < 4; d++) {
        showPattern(d, spin[(step + d * 2) % 7]);
        delay(2);
      }
    }
  }
  // Two full-display flashes
  for (uint8_t f = 0; f < 2; f++) {
    allDigitsOff();
    for (uint8_t s = 0; s < 8; s++) digitalWrite(SEG_PINS[s], segOn());
    for (uint8_t d = 0; d < 4; d++) digitalWrite(DIGIT_PINS[d], digOn());
    delay(150);
    allDigitsOff();
    for (uint8_t s = 0; s < 8; s++) digitalWrite(SEG_PINS[s], segOff());
    delay(120);
  }
  allDigitsOff();
}
