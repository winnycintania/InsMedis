#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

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
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHT_PIN, DHT_TYPE);
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);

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
  display.setCursor(15, 25);
  display.println("Umi Sania, Winny");
  display.display();
  delay(1500);
}

void loop() {
  float suhuDHT = dht.readTemperature();
  float kelembapan = dht.readHumidity();

  ds18b20.requestTemperatures();
  float suhuDS = ds18b20.getTempCByIndex(0);

  if (isnan(suhuDHT) || isnan(kelembapan)) {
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

  // ================= KIRIM JSON KE WEB (SERIAL) =================
  // Format JSON 1 baris agar langsung terbaca oleh HTML GitHub
  Serial.print("{\"dht_temp\":");
  Serial.print(suhuDHT, 1);
  Serial.print(",\"dht_hum\":");
  Serial.print(kelembapan, 1);
  Serial.print(",\"ds_temp\":");
  Serial.print(suhuDS, 1);
  Serial.print(",\"status\":\"");
  Serial.print(statusSuhu);
  Serial.println("\"}");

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
  display.print("STATUS: "); display.print(statusSuhu);

  display.display();
  delay(2000);
}