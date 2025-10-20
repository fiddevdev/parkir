#include <Arduino.h>
#include <ArduinoJson.h>
#ifdef ESP32
#include <WiFi.h>
#include <HTTPClient.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#endif
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Servo
Servo servoMasuk;
Servo servoKeluar;

// WiFi dan server
const char* ssid = "wifi-iot";
const char* password = "password-iot";
const char* server_url = "https://localhost.scode.web.id/2025-rahmat-supratman-sistem-slot-parkir/Api/server.php";

unsigned long delay_iot = 5000;
unsigned long last_request = 0;
DynamicJsonDocument data(2048);

// Pin sensor
int trig_sensor_jarak = 15;
int echo_sensor_jarak = 2;
int trig_sensor_jarak_2 = 4;
int echo_sensor_jarak_2 = 16;
int trig_sensor_jarak_3 = 17;
int echo_sensor_jarak_3 = 5;
int trig_sensor_jarak_4 = 18;
int echo_sensor_jarak_4 = 19;
int trig_sensor_jarak_masuk = 13;
int echo_sensor_jarak_masuk = 12;
int trig_sensor_jarak_kelur = 27;
int echo_sensor_jarak_kelur = 14;

// Pin servo
int pinServoMasuk  = 25;
int pinServoKeluar = 26;

// === Custom karakter kotak ===
byte kotakKosong[8] = {
  B11111,
  B10001,
  B10001,
  B10001,
  B10001,
  B10001,
  B10001,
  B11111
};

byte kotakIsi[8] = {
  B11111,
  B11111,
  B11111,
  B11111,
  B11111,
  B11111,
  B11111,
  B11111
};

// Fungsi baca sensor ultrasonik
int baca_sensor(int trigPin, int echoPin) {
  int pulse, cm;
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  pulse = pulseIn(echoPin, HIGH, 30000); // timeout 30ms
  cm = pulse * 0.034 / 2;
  return cm;
}

// Koneksi WiFi
void setupWiFi() {
  WiFi.begin(ssid, password);
  Serial.print("Menghubungkan WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 10) {
    delay(1000);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" WiFi Terhubung!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println(" Gagal terhubung ke WiFi.");
  }
}

// Fungsi kirim data ke server
void prosesData(String slotString) {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  String url = String(server_url) + "?slot=" + slotString;
  Serial.println("Request ke: " + url);
  http.begin(url);
  http.addHeader("Accept", "application/json");
  int httpCode = http.GET();
  if (httpCode == HTTP_CODE_OK) {
    String response = http.getString();
    Serial.println("Response: " + response);
  } else {
    Serial.println("HTTP Error: " + String(httpCode));
  }
  http.end();
}

void setup() {
  Serial.begin(9600);
  setupWiFi();
  last_request = millis();

  // set pin sensor
  pinMode(trig_sensor_jarak, OUTPUT);
  pinMode(echo_sensor_jarak, INPUT);
  pinMode(trig_sensor_jarak_2, OUTPUT);
  pinMode(echo_sensor_jarak_2, INPUT);
  pinMode(trig_sensor_jarak_3, OUTPUT);
  pinMode(echo_sensor_jarak_3, INPUT);
  pinMode(trig_sensor_jarak_4, OUTPUT);
  pinMode(echo_sensor_jarak_4, INPUT);
  pinMode(trig_sensor_jarak_masuk, OUTPUT);
  pinMode(echo_sensor_jarak_masuk, INPUT);
  pinMode(trig_sensor_jarak_kelur, OUTPUT);
  pinMode(echo_sensor_jarak_kelur, INPUT);

  // inisialisasi servo
  servoMasuk.attach(pinServoMasuk);
  servoKeluar.attach(pinServoKeluar);
  servoMasuk.write(0);
  servoKeluar.write(0);

  // LCD
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, kotakKosong);
  lcd.createChar(1, kotakIsi);
  lcd.clear();
}

void loop() {
  // Baca semua sensor slot
  int sensor_jarak   = baca_sensor(trig_sensor_jarak, echo_sensor_jarak);
  int sensor_jarak_2 = baca_sensor(trig_sensor_jarak_2, echo_sensor_jarak_2);
  int sensor_jarak_3 = baca_sensor(trig_sensor_jarak_3, echo_sensor_jarak_3);
  int sensor_jarak_4 = baca_sensor(trig_sensor_jarak_4, echo_sensor_jarak_4);
  int sensor_jarak_masuk = baca_sensor(trig_sensor_jarak_masuk, echo_sensor_jarak_masuk);
  int sensor_jarak_kelur = baca_sensor(trig_sensor_jarak_kelur, echo_sensor_jarak_kelur);

  // Tentukan status slot (1 = isi, 0 = kosong)
  byte slot1 = (sensor_jarak   > 0 && sensor_jarak   < 8) ? 1 : 0;
  byte slot2 = (sensor_jarak_2 > 0 && sensor_jarak_2 < 8) ? 1 : 0;
  byte slot3 = (sensor_jarak_3 > 0 && sensor_jarak_3 < 8) ? 1 : 0;
  byte slot4 = (sensor_jarak_4 > 0 && sensor_jarak_4 < 8) ? 1 : 0;

  // Gabungkan status slot jadi string biner
  String slotString = String(slot1) + String(slot2) + String(slot3) + String(slot4);

  // Tampilkan di Serial
  Serial.println("=== Status Slot ===");
  Serial.println("Slot1: " + String(slot1 == 1 ? "ISI" : "KOSONG"));
  Serial.println("Slot2: " + String(slot2 == 1 ? "ISI" : "KOSONG"));
  Serial.println("Slot3: " + String(slot3 == 1 ? "ISI" : "KOSONG"));
  Serial.println("Slot4: " + String(slot4 == 1 ? "ISI" : "KOSONG"));
  Serial.println("Slot String: " + slotString);

  // Tampilkan kotak di LCD (tengah)
  lcd.setCursor(6, 0);  // posisikan agar di tengah
  lcd.write(slot1 == 1 ? 1 : 0);
  lcd.setCursor(9, 0);
  lcd.write(slot2 == 1 ? 1 : 0);
  lcd.setCursor(6, 1);
  lcd.write(slot3 == 1 ? 1 : 0);
  lcd.setCursor(9, 1);
  lcd.write(slot4 == 1 ? 1 : 0);

  // Kontrol Servo Masuk
  if (sensor_jarak_masuk > 0 && sensor_jarak_masuk < 10) {
    Serial.println("🚗 Kendaraan masuk terdeteksi!");
    servoMasuk.write(90);
    delay(2000);
    servoMasuk.write(0);
  }

  // Kontrol Servo Keluar
  if (sensor_jarak_kelur > 0 && sensor_jarak_kelur < 10) {
    Serial.println("🚚 Kendaraan keluar terdeteksi!");
    servoKeluar.write(90);
    delay(2000);
    servoKeluar.write(0);
  }

  // Kirim data ke server tiap interval
  if (WiFi.status() == WL_CONNECTED && millis() - last_request >= delay_iot) {
    prosesData(slotString);
    last_request = millis();
  }

  delay(500);
}
