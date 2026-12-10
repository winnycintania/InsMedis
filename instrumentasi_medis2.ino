#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ================= KONFIGURASI WIFI & MQTT =================
const char* ssid = "NAMA_WIFI_KAMU";
const char* password = "PASSWORD_WIFI_KAMU";

const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_topic = "instmedis/umisania_winny/tugas2";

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

// ================= INISIALISASI OBJEK =================
WiFiClient espClient;
PubSubClient client(espClient);

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHT_PIN, DHT_TYPE);
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Menghubungkan ke WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Terhubung!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Menghubungkan ke MQTT Broker...");
    String clientId = "ESP32-UmiWinny-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("TERHUBUNG!");
    } else {
      Serial.print("Gagal, rc=");
      Serial.print(client.state());
      Serial.println(" coba lagi dalam 2 detik");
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
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  float suhuDHT = dht.readTemperature();
  float kelembapan = dht.readHumidity();

  ds18b20.requestTemperatures();
  float suhuDS = ds18b20.getTempCByIndex(0);

  if (isnan(suhuDHT) || isnan(kelembapan)) {
    Serial.println("Gagal membaca DHT11!");
    delay(2000);
    return;
  }

  // ================= KELOLA LED =================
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

  // ================= KIRIM DATA JSON VIA WIFI (MQTT) =================
  String payload = "{";
  payload += "\"dht_temp\":" + String(suhuDHT, 1) + ",";
  payload += "\"dht_hum\":" + String(kelembapan, 1) + ",";
  payload += "\"ds_temp\":" + String(suhuDS, 1) + ",";
  payload += "\"status\":\"" + statusSuhu + "\"";
  payload += "}";

  client.publish(mqtt_topic, payload.c_str());

  // ================= TAMPILKAN DI SERIAL MONITOR =================
  Serial.println("==============================");
  Serial.println("Kelompok: Umi Sania, Winny");
  Serial.print("Terkirim ke Web: ");
  Serial.println(payload);

  // ================= TAMPILKAN DI LAYAR OLED =================
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(15, 0);
  display.println("Umi Sania, Winny");
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);
  
  display.setCursor(0, 16);
  display.print("DHT11   : "); display.print(suhuDHT, 1); display.println(" C");

  display.setCursor(0, 29);
  display.print("Humid   : "); display.print(kelembapan, 1); display.println(" %");

  display.setCursor(0, 42);
  display.print("DS18B20 : "); display.print(suhuDS, 1); display.println(" C");

  display.setCursor(0, 55);
  display.print("WIFI OK | "); display.print(statusSuhu);

  display.display();
  delay(2000);
}
