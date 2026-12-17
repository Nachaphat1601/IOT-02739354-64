#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ESP32Servo.h>

#define DHTPIN 12
#define DHTTYPE DHT22
#define RELAY_PIN 25
#define SERVO_PIN 14
#define LED_GREEN 26
#define LED_RED 27


#define RELAY_ACTIVE_LOW false


LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);
Servo fanServo;


unsigned long prevDhtMillis = 0;
const unsigned long dhtInterval = 5000; 

unsigned long prevServoMillis = 0;
const unsigned long servoInterval = 15; 
// ตัวแปรสถานะ
bool isFanRunning = false;
int servoPos = 0;
int servoStep = 1;

void setRelayState(bool on) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, on ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  }
}

void initLCD() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Starting...!");
  delay(1500);
  lcd.clear();
}

void displayLCD(float temp, float hum) {
  // เขียนทับช่องว่างด้านท้ายเพื่อลดการกะพริบของจอ
  lcd.setCursor(0, 0);
  lcd.print("Temp: " + String(temp, 1) + " C   ");
  lcd.setCursor(0, 1);
  lcd.print("Hum:  " + String(hum, 1) + " %   ");
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);

  setRelayState(false);
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);

  initLCD();
  dht.begin();


  fanServo.attach(SERVO_PIN, 500, 2400);
  fanServo.write(servoPos);
}

void loop() {
  unsigned long currentMillis = millis();

  if (prevDhtMillis == 0 || (currentMillis - prevDhtMillis >= dhtInterval)) {
    prevDhtMillis = currentMillis;

    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();

    if (isnan(humidity) || isnan(temperature)) {
      Serial.println("DHT Read Error!");
      lcd.setCursor(0, 0);
      lcd.print("DHT Read Error! ");
      lcd.setCursor(0, 1);
      lcd.print("                ");
    } else {
      Serial.printf("Temp: %.1f C | Hum: %.1f %%\n", temperature, humidity);
      displayLCD(temperature, humidity);

      if (temperature >= 33.0) {
        setRelayState(true);
        digitalWrite(LED_RED, HIGH);
        digitalWrite(LED_GREEN, LOW);
        isFanRunning = true;
      } else {
        setRelayState(false);
        digitalWrite(LED_GREEN, HIGH);
        digitalWrite(LED_RED, LOW);
        isFanRunning = false;
      }
    }
  }


  if (isFanRunning && (currentMillis - prevServoMillis >= servoInterval)) {
    prevServoMillis = currentMillis;
    servoPos += servoStep;

    if (servoPos >= 180) {
      servoPos = 180;
      servoStep = -abs(servoStep);
    } else if (servoPos <= 0) {
      servoPos = 0;
      servoStep = abs(servoStep);
    }
    fanServo.write(servoPos);
  }
}