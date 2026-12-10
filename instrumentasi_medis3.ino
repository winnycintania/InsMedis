#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "MAX30100_PulseOximeter.h"

// ================= KONFIGURASI WIFI & MQTT =================
const char* ssid = "NAMA_WIFI_KAMU";
const char* password = "PASSWORD_WIFI_KAMU";

const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_topic = "instmedis/umisania_winny/tugas3";

// ================= KONFIGURASI PIN =================
#define DHT_PIN 4
#define DHT_TYPE DHT11
#define DS18B20_PIN 5

#define LED_HIJAU 25
#define LED_KUNING 26
#define LED_MERAH 27

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define REPORTING_PERIOD_MS 2000

// ================= INISIALISASI OBJEK =================
WiFiClient espClient;
PubSubClient client(espClient);

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHT_PIN, DHT_TYPE);
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
PulseOximeter pox;

uint32_t tsLastReport = 0;

void onBeatDetected() {
  Serial.println("Beat!");
}

void setup_wifi() {
  delay(10);
  Serial.print("Menghubungkan ke WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Terhubung!");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Menghubungkan ke MQTT Broker...");
    String clientId = "ESP32-UmiWinny-T3-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("TERHUBUNG!");
    } else {
      Serial.print("Gagal, rc=");
      Serial.print(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_HIJAU, OUTPUT);
  pinMode(LED_KUNING, OUTPUT);
  pinMode(LED_MERAH, OUTPUT);
  digitalWrite(LED_HIJAU, LOW);
  digitalWrite(LED_KUNING, LOW);
  digitalWrite(LED_MERAH, LOW);

  dht.begin();
  ds18b20.begin();

  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED tidak ditemukan!");
    while (true);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(15, 20);
  display.println("Umi Sania, Winny");
  display.setCursor(15, 38);
  display.println("Connecting WiFi...");
  display.display();

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);

  // Inisialisasi MAX30100
  Serial.print("Inisialisasi MAX30100...");
  if (!pox.begin()) {
    Serial.println("GAGAL!");
    display.clearDisplay();
    display.setCursor(0, 25);
    display.println("MAX30100 GAGAL!");
    display.display();
    while (true);
  } else {
    Serial.println("BERHASIL!");
  }

  pox.setIRLedCurrent(MAX30100_LED_CURR_24MA);
  pox.setOnBeatDetectedCallback(onBeatDetected);
}

void loop() {
  // Wajib dipanggil terus-menerus tanpa delay
  pox.update();

  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  if (millis() - tsLastReport > REPORTING_PERIOD_MS) {
    tsLastReport = millis();

    // 1. Baca MAX30100
    float bpm = pox.getHeartRate();
    uint8_t spo2 = pox.getSpO2();

    // 2. Baca Suhu
    float suhuDHT = dht.readTemperature();
    float kelembapan = dht.readHumidity();
    ds18b20.requestTemperatures();
    float suhuDS = ds18b20.getTempCByIndex(0);

    if (isnan(suhuDHT) || isnan(kelembapan)) {
      suhuDHT = 0.0;
      kelembapan = 0.0;
    }

    // 3. Kelola LED Suhu
    digitalWrite(LED_HIJAU, LOW);
    digitalWrite(LED_KUNING, LOW);
    digitalWrite(LED_MERAH, LOW);

    String statusSuhu = "NORMAL";
    if (suhuDS < 30.0) {
      digitalWrite(LED_HIJAU, HIGH);
      statusSuhu = "NORMAL";
    } else if (suhuDS >= 30.0 && suhuDS < 35.0) {
      digitalWrite(LED_KUNING, HIGH);
      statusSuhu = "WASPADA";
    } else {
      digitalWrite(LED_MERAH, HIGH);
      statusSuhu = "PANAS";
    }

    // 4. Status Detak Jantung
    String statusJantung = "MENUNGGU JARI";
    if (bpm > 0) {
      if (bpm < 60) statusJantung = "BRADIKARDIA";
      else if (bpm <= 100) statusJantung = "NORMAL";
      else statusJantung = "TAKIKARDIA";
    }

    // 5. Kirim JSON via MQTT
    String payload = "{";
    payload += "\"dht_temp\":" + String(suhuDHT, 1) + ",";
    payload += "\"dht_hum\":" + String(kelembapan, 1) + ",";
    payload += "\"ds_temp\":" + String(suhuDS, 1) + ",";
    payload += "\"bpm\":" + String(bpm, 1) + ",";
    payload += "\"spo2\":" + String(spo2) + ",";
    payload += "\"status_suhu\":\"" + statusSuhu + "\",";
    payload += "\"status_jantung\":\"" + statusJantung + "\"";
    payload += "}";

    client.publish(mqtt_topic, payload.c_str());

    // 6. Serial Monitor
    Serial.println("==============================");
    Serial.println("Kelompok: Umi Sania, Winny");
    Serial.print("Terkirim: ");
    Serial.println(payload);

    // 7. Layar OLED
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(15, 0);
    display.println("Umi Sania, Winny");
    display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

    display.setCursor(0, 14);
    display.print("DHT11: "); display.print(suhuDHT, 1); display.print("C ");
    display.print(kelembapan, 0); display.println("%");

    display.setCursor(0, 26);
    display.print("DS18 : "); display.print(suhuDS, 1); display.println(" C");

    display.setCursor(0, 38);
    display.print("BPM  : "); display.print(bpm, 1); display.println(" bpm");

    display.setCursor(0, 50);
    display.print("SpO2 : "); display.print(spo2); display.println(" %");

    display.display();
  }
}