#include <Arduino.h>

const int LED_RED = 18;
const int LED_GREEN = 19;
const int BUTTON_PIN = 21;

void setup() {
  Serial.begin(115200);

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);


  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop() {

  int buttonState = digitalRead(BUTTON_PIN);

  if (buttonState == LOW) {

    digitalWrite(LED_RED, HIGH);
    digitalWrite(LED_GREEN, LOW);
  } else {

    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_GREEN, HIGH);
  }

  delay(50); 
}