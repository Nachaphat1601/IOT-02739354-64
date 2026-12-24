#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

// WiFi & MQTT Config
const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;
const char* topic_sub = "WN/homework3/env"; // ตรงกับฝั่ง Publisher

// Pin Config (ตรงกับ diagram.json)
const int RELAY_PIN = 25;
const int SERVO_PIN = 14;
const int LED_RED_PIN = 27;
const int LED_GREEN_PIN = 26;

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo fanServo;

bool isFanOn = false;
int fanAngle = 0;
int fanStep = 15;
unsigned long lastFanMove = 0;

void setup_wifi() {
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected! IP: " + WiFi.localIP().toString());
}

void processMessage(String msg) {
  int commaIndex = msg.indexOf(',');
  if (commaIndex == -1) return;

  float temp = msg.substring(0, commaIndex).toFloat();
  float hum = msg.substring(commaIndex + 1).toFloat();

  // แสดงผลบนจอ LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temp: " + String(temp, 1) + " C");
  lcd.setCursor(0, 1);
  lcd.print("Hum : " + String(hum, 1) + " %");

  // ตรวจสอบเงื่อนไขอุณหภูมิ 33 องศา
  if (temp >= 33.0) {
    digitalWrite(LED_RED_PIN, HIGH);
    digitalWrite(LED_GREEN_PIN, LOW);
    digitalWrite(RELAY_PIN, HIGH); // สั่ง Relay ทำงาน
    isFanOn = true;
    Serial.println("Status: HOT (>=33C) -> Fan ON, Red LED ON");
  } else {
    digitalWrite(LED_RED_PIN, LOW);
    digitalWrite(LED_GREEN_PIN, HIGH);
    digitalWrite(RELAY_PIN, LOW);  // ตัดการทำงาน Relay
    isFanOn = false;
    fanServo.write(0); // หยุดที่ 0 องศา
    Serial.println("Status: NORMAL (<33C) -> Fan OFF, Green LED ON");
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String recvMsg = "";
  for (unsigned int i = 0; i < length; i++) {
    recvMsg += (char)payload[i];
  }
  Serial.println("Message arrived [" + String(topic) + "]: " + recvMsg);
  processMessage(recvMsg);
}

void reconnectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Attempting MQTT connection...");
    // สุ่ม clientId ให้ไม่ซ้ำกับใคร
    String clientId = "ESP32-SUB-" + String(random(0xffff), HEX) + "-" + String(millis());
    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("connected!");
      mqttClient.subscribe(topic_sub);
    } else {
      Serial.print("failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);

  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(LED_RED_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, HIGH);

  // ระบุช่วง pulse width มาตรฐาน 500-2400 us เพื่อให้หมุนชัวร์บน Wokwi
  fanServo.attach(SERVO_PIN, 500, 2400);
  fanServo.write(90); // ทดสอบขยับไป 90 องศาตอนเปิดเครื่อง

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Starting...!");

  setup_wifi();
  mqttClient.setServer(mqttServer, mqttPort);
  mqttClient.setCallback(mqttCallback);
}

void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  // จำลองพัดลมหมุนด้วย Servo แบบไม่บล็อกการทำงานของ MQTT
  if (isFanOn && (millis() - lastFanMove >= 100)) {
    lastFanMove = millis();
    fanAngle += fanStep;
    if (fanAngle >= 180 || fanAngle <= 0) {
      fanStep = -fanStep;
    }
    fanServo.write(fanAngle);
  }
}