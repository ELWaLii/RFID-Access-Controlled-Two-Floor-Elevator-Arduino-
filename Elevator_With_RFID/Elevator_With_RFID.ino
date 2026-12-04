#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>

// ---------- Pins ----------
#define RST_PIN    9
#define SS_PIN     7

#define BUZZER     2
#define GREEN_LED  3
#define RED_LED    4

const int IR1 = 8;     // Floor 1 sensor (LOW = elevator is at floor 1)
const int IR2 = A2;    // Floor 2 sensor (LOW = elevator is at floor 2) - moved off pin 10 (SPI SS)

const int servo1Pin = 5;
const int servo2Pin = 6;

const int sw1 = A3;    // Floor 1 call switch (HIGH = pressed)
const int sw2 = A4;    // Floor 2 call switch (HIGH = pressed)

const int OUT_Motor_1 = A0;   // To motor controller IN1
const int OUT_Motor_2 = A1;   // To motor controller IN2
const int ENABLE_PIN  = A5;   // Motor enable (note: A5 is NOT a PWM pin on Uno/Nano)

const int SPEED = 150;

// ---------- Settings ----------
#define DEBUG_IR false                         // true = print IR sensor values
const unsigned long ACCESS_WINDOW = 10000;     // ms the card stays valid while idle
const unsigned long MOTOR_TIMEOUT = 15000;     // ms max continuous motor run (safety)

// Allowed cards (UID in uppercase HEX, separated by spaces)
const String allowedTags[] = {
  "AA BB CC DD"          // <-- replace with your card UID
  // , "10 6B 0F 1B"
};
const int TAG_COUNT = sizeof(allowedTags) / sizeof(allowedTags[0]);

// ---------- Objects ----------
MFRC522 mfrc522(SS_PIN, RST_PIN);
Servo Servo1;
Servo Servo2;

// ---------- State ----------
bool accessGranted = false;
bool motorRunning = false;
unsigned long accessStart = 0;
unsigned long motorStart = 0;
unsigned long lastWarning = 0;
int lastFloor = 0;

// ---------- Prototypes ----------
String dumpByteArray(byte *buffer, byte bufferSize);
void handleCard();
void openDoor();
void floorSwitching();
void unknownTag();
void putCard();
void goUp();
void goDown();
void stopMotor();
void defaultState();

void setup() {
  Serial.begin(9600);
  SPI.begin();

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);

  pinMode(IR1, INPUT_PULLUP);
  pinMode(IR2, INPUT_PULLUP);

  pinMode(sw1, INPUT);
  pinMode(sw2, INPUT);

  pinMode(OUT_Motor_1, OUTPUT);
  pinMode(OUT_Motor_2, OUTPUT);
  pinMode(ENABLE_PIN, OUTPUT);

  Servo1.attach(servo1Pin);
  Servo2.attach(servo2Pin);

  defaultState();

  mfrc522.PCD_Init();
  delay(5);
  Serial.print(F("Reader: "));
  mfrc522.PCD_DumpVersionToSerial();
  Serial.println(F("Ready. Scan a card..."));
}

void loop() {
#if DEBUG_IR
  Serial.print(F("IR1: "));
  Serial.print(digitalRead(IR1));
  Serial.print(F("  IR2: "));
  Serial.println(digitalRead(IR2));
#endif

  handleCard();

  if (accessGranted) {
    // Keep the access window alive while the elevator is moving
    if (motorRunning) {
      accessStart = millis();
      if (millis() - motorStart > MOTOR_TIMEOUT) {
        Serial.println(F("Motor timeout! Stopping."));
        stopMotor();
        accessGranted = false;
        defaultState();
        return;
      }
    } else if (millis() - accessStart > ACCESS_WINDOW) {
      Serial.println(F("Access expired."));
      accessGranted = false;
      defaultState();
      return;
    }
    floorSwitching();
  } else {
    // No valid card: block the switches and warn (at most every 1.5 s)
    if ((digitalRead(sw1) == HIGH || digitalRead(sw2) == HIGH) &&
        millis() - lastWarning > 1500) {
      lastWarning = millis();
      putCard();
    }
  }
}

void handleCard() {
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  Serial.print(F("Card UID: "));
  String content = dumpByteArray(mfrc522.uid.uidByte, mfrc522.uid.size);
  Serial.println(content);

  bool isAllowed = false;
  for (int i = 0; i < TAG_COUNT; i++) {
    if (content == allowedTags[i]) {
      isAllowed = true;
      break;
    }
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();

  if (isAllowed) {
    openDoor();
    accessGranted = true;
    accessStart = millis();
  } else {
    unknownTag();
  }
}

String dumpByteArray(byte *buffer, byte bufferSize) {
  String content = "";
  for (byte i = 0; i < bufferSize; i++) {
    content.concat(buffer[i] < 0x10 ? " 0" : " ");
    content.concat(String(buffer[i], HEX));
  }
  content.toUpperCase();
  return content.substring(1);
}

void openDoor() {
  Serial.println(F("Welcome! Access granted"));

  digitalWrite(GREEN_LED, HIGH);
  tone(BUZZER, 2000);
  delay(1000);

  digitalWrite(GREEN_LED, LOW);
  noTone(BUZZER);
}

void floorSwitching() {
  analogWrite(ENABLE_PIN, SPEED);

  bool atFloor1 = (digitalRead(IR1) == LOW);
  bool atFloor2 = (digitalRead(IR2) == LOW);

  // Report floor only when it changes
  int currentFloor = atFloor1 ? 1 : (atFloor2 ? 2 : 0);
  if (currentFloor != lastFloor) {
    lastFloor = currentFloor;
    if (currentFloor == 1) Serial.println(F("First floor access"));
    if (currentFloor == 2) Serial.println(F("Second floor access"));
  }

  if (digitalRead(sw2) == HIGH && !atFloor2) {
    goUp();
  } else if (digitalRead(sw1) == HIGH && !atFloor1) {
    goDown();
  } else {
    stopMotor();
  }
}

void unknownTag() {
  Serial.println(F("This tag isn't allowed!"));
  for (int flash = 0; flash < 5; flash++) {
    digitalWrite(RED_LED, HIGH);
    tone(BUZZER, 300);
    delay(100);

    digitalWrite(RED_LED, LOW);
    noTone(BUZZER);
    delay(100);
  }
}

void putCard() {
  Serial.println(F("Can't access without card..."));

  digitalWrite(RED_LED, HIGH);
  tone(BUZZER, 300);
  delay(100);

  digitalWrite(RED_LED, LOW);
  noTone(BUZZER);
}

void goUp() {
  if (!motorRunning) {
    motorRunning = true;
    motorStart = millis();
  }
  digitalWrite(OUT_Motor_2, HIGH);
  digitalWrite(OUT_Motor_1, LOW);
}

void goDown() {
  if (!motorRunning) {
    motorRunning = true;
    motorStart = millis();
  }
  digitalWrite(OUT_Motor_2, LOW);
  digitalWrite(OUT_Motor_1, HIGH);
}

void stopMotor() {
  motorRunning = false;
  digitalWrite(OUT_Motor_1, LOW);
  digitalWrite(OUT_Motor_2, LOW);
}

void defaultState() {
  Servo1.write(0);
  Servo2.write(0);
  stopMotor();
  digitalWrite(ENABLE_PIN, LOW);
}