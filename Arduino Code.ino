#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>


LiquidCrystal_I2C lcd(0x27, 16, 2);


// ==== PINS ====
const int ledPins[3]    = {3, 5, 6};     // 3 LEDs (one per button)
const int buttonPins[3] = {A0, A1, A2};  // 3 game buttons
const int potPin        = A3;            // potentiometer
const int buzzerPin     = 12;            // LOW-trigger buzzer
const int servoPin      = 7;             // servo FS90R
const int setButtonPin  = 2;             // SET / confirm
const int resetButtonPin = 8;            // RESET (long press ≥1s)


Servo myServo;


// ==== GAME VARIABLES ====
const int MAX_STEPS = 10;
int sequenceSteps[MAX_STEPS];
int playerSteps[MAX_STEPS];


bool resetRequested = false;


// ============================================================================
//                     RESET HANDLING (PIN 8, LONG PRESS)
// ============================================================================


void triggerReset() {
  if (resetRequested) return;  // already triggered
  resetRequested = true;


  myServo.write(90);
  // stop buzzer + LEDs
  digitalWrite(buzzerPin, HIGH);
  Serial.println("BUZZER:OFF");
  for (int i = 0; i < 3; i++) digitalWrite(ledPins[i], LOW);
  Serial.println("LED:-1");


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Resetting...");


  // brief feedback; not using safeDelay here to avoid recursion
  digitalWrite(buzzerPin, LOW);
  Serial.println("BUZZER:ON");
  delay(300);
  digitalWrite(buzzerPin, HIGH);
  Serial.println("BUZZER:OFF");
}


// call this very often
void updateResetState() {
  static bool wasPressed = false;
  static unsigned long pressStart = 0;


  bool pressed = (digitalRead(resetButtonPin) == LOW);


  if (pressed && !wasPressed) {
    wasPressed = true;
    pressStart = millis();
  } else if (pressed && wasPressed) {
    if (!resetRequested && (millis() - pressStart >= 1000)) {
      triggerReset();
    }
  } else if (!pressed && wasPressed) {
    wasPressed = false;
  }
}


// safe delay that can be interrupted by reset
void safeDelay(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    updateResetState();
    if (resetRequested) return;
    delay(1);
  }
}


// ============================================================================
//                                BUZZER
// ============================================================================


void buzzerOn() {
  digitalWrite(buzzerPin, LOW);
  Serial.println("BUZZER:ON");
}


void buzzerOff() {
  digitalWrite(buzzerPin, HIGH);   // HIGH = OFF for low-trigger module
  Serial.println("BUZZER:OFF");
}


void beepShort() {
  buzzerOn();
  safeDelay(100);
  buzzerOff();
}


void beepMedium() {
  buzzerOn();
  safeDelay(250);
  buzzerOff();
}


void longTone1s() {  // 1-second “teeeet”
  buzzerOn();
  safeDelay(1000);
  buzzerOff();
}


// ~5s happy win “song”
void winSong() {
  for (int i = 0; i < 5 && !resetRequested; i++) {
    // pattern: short, short, medium, short
    beepShort();
    safeDelay(100);
    beepShort();
    safeDelay(100);
    beepMedium();
    safeDelay(150);
    beepShort();
    safeDelay(250);
  }
}


// ~5s sad lose “song”
void loseSong() {
  for (int i = 0; i < 4 && !resetRequested; i++) {
    // pattern: medium, gap, medium, long pause
    beepMedium();
    safeDelay(200);
    beepMedium();
    safeDelay(600);
  }
}


// ============================================================================
//                           LED HELPERS
// ============================================================================


void allLedsOff() {
  for (int i = 0; i < 3; i++) digitalWrite(ledPins[i], LOW);
  Serial.println("LED:-1");
}


void ledOn(int idx) {
  allLedsOff();
  if (idx >= 0 && idx < 3) {
    digitalWrite(ledPins[idx], HIGH);
    Serial.print("LED:");
    Serial.println(idx);
  }
}


// ============================================================================
//                DIFFICULTY → NUMBER OF ROUNDS (ALL GAMES)
// ============================================================================


int getRoundsForDifficulty(int diff) {
  if (diff == 1) return 5;
  if (diff == 2) return 6;
  if (diff == 3) return 7;
  if (diff == 4) return 8;
  return 5;
}


// ============================================================================
//                            SET BUTTON (PIN 2)
// ============================================================================


bool setPressed() {
  return (digitalRead(setButtonPin) == LOW);
}


// ============================================================================
//                         DIFFICULTY SELECTION
// ============================================================================


int selectDifficulty(const char* titleLine) {
  resetRequested = false;


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(titleLine);
  lcd.setCursor(0, 1);
  lcd.print("Select difficulty");
  safeDelay(1200);
  if (resetRequested) return 0;


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Knob 1-4");
  lcd.setCursor(0, 1);
  lcd.print("Press SET btn");


  while (!resetRequested) {
    updateResetState();
    if (resetRequested) return 0;


    int potVal = analogRead(potPin);
    int level = map(potVal, 0, 1023, 1, 5);
    if (level > 4) level = 4;


    lcd.setCursor(14, 1);
    lcd.print("D");
    lcd.print(level);


    if (setPressed()) {
      // report difficulty
      Serial.print("DIFF:");
      Serial.println(level);


      beepShort();
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Difficulty set:");
      lcd.setCursor(14, 0);
      lcd.print(level);
      lcd.setCursor(0, 1);
      lcd.print("Game starting...");
      safeDelay(1000);
      return level;
    }


    safeDelay(40);
  }
  return 0;
}


// ============================================================================
//                                MAIN MENU
// ============================================================================


int showMainMenu() {
  resetRequested = false;


  while (true) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Choose your game");
    lcd.setCursor(0, 1);
    lcd.print("Game: ");


    while (!resetRequested) {
      updateResetState();
      if (resetRequested) return 0;


      int potVal = analogRead(potPin);
      int game = map(potVal, 0, 1023, 1, 5);
      if (game > 4) game = 4;


      lcd.setCursor(7, 1);
      lcd.print(game);
      lcd.print("  ");


      if (setPressed()) {
        // report selected game
        Serial.print("GAME:");
        Serial.println(game);


        beepShort();
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Selected Game ");
        lcd.print(game);
        safeDelay(800);
        return game;
      }


      safeDelay(60);
    }


    // if resetRequested, loop restarts and redraws menu
    resetRequested = false;


   
  }
}


// ============================================================================
//                               COUNTDOWN
// ============================================================================


bool countdown() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Get ready...");
  safeDelay(800);
  if (resetRequested) return true;


  for (int n = 3; n >= 1; n--) {
    lcd.clear();
    lcd.setCursor(7, 0);
    lcd.print(n);
    beepShort();
    safeDelay(1000);
    if (resetRequested) return true;
  }
  return false;
}


// ============================================================================
//                     SEQUENCE HELPERS (Games 1 & 4)
// ============================================================================


void generateSequence(int len) {
  for (int i = 0; i < len; i++) sequenceSteps[i] = random(0, 3);
}


bool showSequence(int len, int speedLevel) {
  int speed = 900 - (speedLevel - 1) * 150; // 900, 750, 600, 450


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Watch pattern");


  for (int i = 0; i < len; i++) {
    if (resetRequested) return false;
    int idx = sequenceSteps[i];
    ledOn(idx);
    beepShort();
    safeDelay(speed);
    allLedsOff();
    safeDelay(200);
  }


  beepShort();
  return !resetRequested;
}


int getPlayerInput(int len) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Your turn!");


  int count = 0;
  unsigned long lastPress = millis();


  while (!resetRequested) {
    updateResetState();
    if (resetRequested) return 0;


    if (millis() - lastPress >= 5000) return count;


    for (int i = 0; i < 3; i++) {
      if (digitalRead(buttonPins[i]) == LOW) {
        playerSteps[count] = i;
        count++;
        lastPress = millis();


        // report button press
        Serial.print("BTN:");
        Serial.println(i);


        ledOn(i);
        beepShort();
        safeDelay(150);
        allLedsOff();


        if (count >= len) return count;
      }
    }


    safeDelay(20);
  }


  return 0;
}


bool checkWinNormal(int len, int inputLen) {
  if (inputLen != len) return false;
  for (int i = 0; i < len; i++)
    if (playerSteps[i] != sequenceSteps[i]) return false;
  return true;
}


bool checkWinReverse(int len, int inputLen) {
  if (inputLen != len) return false;
  for (int i = 0; i < len; i++)
    if (playerSteps[i] != sequenceSteps[len - 1 - i]) return false;
  return true;
}


// ============================================================================
//                               WIN / LOSE
// ============================================================================


void celebrateWin() {
  if (resetRequested) return;
  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.print("YOU WIN!");


  Serial.println("RESULT:WIN");


  // start servo + song in parallel feeling
  myServo.write(0);  // spin
  unsigned long t0 = millis();
  while (millis() - t0 < 5000 && !resetRequested) {
    updateResetState();
    winSong();
    break;      // ensure we don't restart the song multiple times
  }
  myServo.write(90); // stop
}


void showLose() {
  if (resetRequested) return;
  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.print("YOU LOSE");


  Serial.println("RESULT:LOSE");


  loseSong();
}


// ============================================================================
//                         GAME 1: NORMAL SEQUENCE
// ============================================================================


void playSequenceGame() {
  resetRequested = false;


  int difficulty = selectDifficulty("Game 1: Sequence");
  if (difficulty == 0 || resetRequested) return;


  int rounds = getRoundsForDifficulty(difficulty);


  if (countdown() || resetRequested) return;


  // Game start tone for all games
  longTone1s();         // "game started"
  safeDelay(1000);      // 1s pause
  if (resetRequested) return;


  generateSequence(rounds);
  if (!showSequence(rounds, difficulty) || resetRequested) return;


  // “Your turn” tone (1s)
  longTone1s();
  if (resetRequested) return;


  int inputLen = getPlayerInput(rounds);
  if (resetRequested) return;


  if (checkWinNormal(rounds, inputLen)) celebrateWin();
  else showLose();


  if (resetRequested) return;


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Returning to menu");
  safeDelay(1500);
}


// ============================================================================
//                         GAME 2: REFLEX
// ============================================================================


unsigned long getReflexLimitMs(int difficulty) {
  if (difficulty == 1) return 2000;
  if (difficulty == 2) return 1500;
  if (difficulty == 3) return 1000;
  if (difficulty == 4) return 500;
  return 1000;
}


void playReflexGame() {
  resetRequested = false;


  int difficulty = selectDifficulty("Game 2: Reflex");
  if (difficulty == 0 || resetRequested) return;


  int rounds = getRoundsForDifficulty(difficulty);
  unsigned long limit = getReflexLimitMs(difficulty);


  if (countdown() || resetRequested) return;


  // Game start tone
  longTone1s();
  safeDelay(1000);
  if (resetRequested) return;


  for (int round = 0; round < rounds && !resetRequested; round++) {
    updateResetState();
    if (resetRequested) return;


    Serial.print("ROUND:");
    Serial.println(round + 1);


    int target = random(0, 3);
    allLedsOff();


    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Round ");
    lcd.print(round + 1);
    lcd.print("/");
    lcd.print(rounds);


    ledOn(target);
    beepShort();


    unsigned long start = millis();
    bool success = false;
    long reaction = -1;


    while (millis() - start < limit && !resetRequested) {
      updateResetState();
      if (resetRequested) return;


      for (int i = 0; i < 3; i++) {
        if (digitalRead(buttonPins[i]) == LOW) {
          digitalWrite(ledPins[target], LOW);
          Serial.println("LED:-1");


          // report button press
          Serial.print("BTN:");
          Serial.println(i);


          reaction = (long)(millis() - start);


          if (i == target) {
            // correct
            success = true;
            beepShort();
            Serial.print("RT:");
            Serial.println(reaction);
          } else {
            // wrong button
            Serial.println("RT:-1");
            showLose();
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Returning to menu");
            safeDelay(1500);
            return;
          }


          safeDelay(200);
          allLedsOff();
          break;
        }
      }
      if (success) break;
      safeDelay(5);
    }


    allLedsOff();


    if (!success && !resetRequested) {
      // timeout
      Serial.print("RT:");
      Serial.println(limit + 1);


      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Too slow!");
      showLose();
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Returning to menu");
      safeDelay(1500);
      return;
    }


    safeDelay(300);
  }


  if (resetRequested) return;


  celebrateWin();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Returning to menu");
  safeDelay(1500);
}


// ============================================================================
//                         GAME 3: BLINDFOLD
// ============================================================================


void playSoundPattern(int patternIndex) {
  if (patternIndex == 0) {
    beepShort();
  } else if (patternIndex == 1) {
    beepShort(); safeDelay(150); beepShort();
  } else if (patternIndex == 2) {
    for (int i = 0; i < 3; i++) { beepShort(); safeDelay(150); }
  }
}


bool showBlindfoldSequence(int len, int speedLevel) {
  int gap = 900 - (speedLevel - 1) * 150;


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Listen carefully");


  for (int i = 0; i < len; i++) {
    if (resetRequested) return false;
    playSoundPattern(sequenceSteps[i]);
    safeDelay(gap);
  }


  beepShort();
  return !resetRequested;
}


int getBlindfoldInput(int len) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Your turn...");


  int count = 0;
  unsigned long lastPress = millis();


  while (!resetRequested) {
    updateResetState();
    if (resetRequested) return 0;


    if (millis() - lastPress >= 5000) return count;


    for (int i = 0; i < 3; i++) {
      if (digitalRead(buttonPins[i]) == LOW) {
        playerSteps[count] = i;
        count++;
        lastPress = millis();


        Serial.print("BTN:");
        Serial.println(i);


        beepShort();
        safeDelay(100);
        if (count >= len) return count;
      }
    }


    safeDelay(20);
  }


  return 0;
}


void playBlindfoldGame() {
  resetRequested = false;


  int difficulty = selectDifficulty("Game 3: Blindfold");
  if (difficulty == 0 || resetRequested) return;


  int rounds = getRoundsForDifficulty(difficulty);


  if (countdown() || resetRequested) return;


  // Game start tone
  longTone1s();
  safeDelay(1000);
  if (resetRequested) return;


  generateSequence(rounds);
  if (!showBlindfoldSequence(rounds, difficulty) || resetRequested) return;


  // “Your turn” tone
  longTone1s();
  if (resetRequested) return;


  int inputLen = getBlindfoldInput(rounds);
  if (resetRequested) return;


  if (checkWinNormal(rounds, inputLen)) celebrateWin();
  else showLose();


  if (resetRequested) return;


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Returning to menu");
  safeDelay(1500);
}


// ============================================================================
//                         GAME 4: REVERSE SEQUENCE
// ============================================================================


void playReverseSequenceGame() {
  resetRequested = false;


  int difficulty = selectDifficulty("Game 4: Reverse");
  if (difficulty == 0 || resetRequested) return;


  int rounds = getRoundsForDifficulty(difficulty);


  if (countdown() || resetRequested) return;


  // Game start tone
  longTone1s();
  safeDelay(1000);
  if (resetRequested) return;


  generateSequence(rounds);
  if (!showSequence(rounds, difficulty) || resetRequested) return;


  // “Your turn” tone
  longTone1s();
  if (resetRequested) return;


  int inputLen = getPlayerInput(rounds);
  if (resetRequested) return;


  if (checkWinReverse(rounds, inputLen)) celebrateWin();
  else showLose();


  if (resetRequested) return;


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Returning to menu");
  safeDelay(1500);
}


// ============================================================================
//                               SETUP
// ============================================================================


void setup() {
  Serial.begin(9600);
  Serial.println("ARDUINO_READY");


  for (int i = 0; i < 3; i++) pinMode(ledPins[i], OUTPUT);
  for (int i = 0; i < 3; i++) pinMode(buttonPins[i], INPUT_PULLUP);


  pinMode(setButtonPin, INPUT_PULLUP);
  pinMode(resetButtonPin, INPUT_PULLUP);


  pinMode(buzzerPin, OUTPUT);
  buzzerOff();


  myServo.attach(servoPin);
  myServo.write(90);


  lcd.init();
  lcd.backlight();


  randomSeed(analogRead(potPin));


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Multi-Game System");
  lcd.setCursor(0, 1);
  lcd.print("Ready...");
  delay(1500);
}


// ============================================================================
//                                LOOP
// ============================================================================


void loop() {
  resetRequested = false;
  int game = showMainMenu();
  if (resetRequested || game == 0) return;


  if      (game == 1) playSequenceGame();
  else if (game == 2) playReflexGame();
  else if (game == 3) playBlindfoldGame();
  else if (game == 4) playReverseSequenceGame();


  // Neutral state
  buzzerOff();
  allLedsOff();
  myServo.write(90);
}
