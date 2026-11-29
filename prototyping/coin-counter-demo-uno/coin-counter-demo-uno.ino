// Coin Counter Demo — Arduino Uno version, NO DISPLAY (Project Mushroom)
// Press the button, earn a coin. The buzzer plays the coin ding, and the
// coin count prints to the Serial Monitor on your computer. Every 10 coins
// = ITEM BOX fanfare. The Serial Monitor is the screen for today.
//
// Parts: Arduino Uno, breadboard, jumper wires, 1 push button,
// 1 passive buzzer.
//
// Wiring:
//   - Button: one side -> D2, other side -> GND
//   - Passive buzzer: + -> D3, - -> GND
//     (use the PASSIVE buzzer — the active one only beeps one note)
 
// 
// After uploading: Tools > Serial Monitor, set the baud rate to 9600.
// Your son presses the button, the buzzer dings, and the coins climb
// on the screen.
//
// When a display arrives (OLED or 16x2 LCD), the same game gains a screen —
// the ESP32 version (coin-counter-demo.ino) already has the OLED code.
//
// In the Arduino IDE: Tools > Board > Arduino Uno, pick the Port, Upload.
// No extra board package needed — Uno support is built into the IDE.

const uint8_t BUTTON_PIN = 2;   // Uno digital pin 2
const uint8_t BUZZER_PIN = 3;   // Uno digital pin 3

int coins = 0;
bool lastButton = HIGH;
unsigned long lastPress = 0;

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Serial.begin(9600);
  Serial.println("MARIO KART COIN COUNTER");
  Serial.println("Press the button to earn coins!");
  Serial.print("COINS: ");
  Serial.println(coins);
}

void loop() {
  bool pressed = (digitalRead(BUTTON_PIN) == LOW);
  // Edge detect + 150 ms debounce: one coin per press, no double-counts
  if (pressed && !lastButton && millis() - lastPress > 150) {
    lastPress = millis();
    coins++;
    coinDing();
    if (coins % 10 == 0) itemBox();
    Serial.print("COINS: ");
    Serial.println(coins);
  }
  lastButton = pressed;
}

void coinDing() {
  tone(BUZZER_PIN, 988, 100);   // B5
  delay(110);
  tone(BUZZER_PIN, 1319, 200);  // E6
}

void itemBox() {
  tone(BUZZER_PIN, 523, 120); delay(130);  // C5
  tone(BUZZER_PIN, 659, 120); delay(130);  // E5
  tone(BUZZER_PIN, 784, 250); delay(260);  // G5
  Serial.println("*** ITEM BOX! ***");
}
