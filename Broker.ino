#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>

const char* ssid = "vivo Y29";
const char* password = "winwinii";

const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* topic = "kelompok_8/ds18b20";

#define ONE_WIRE_BUS 4
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastPublish = 0;
const unsigned long PUBLISH_INTERVAL = 2000;

void setup_wifi() {
  Serial.printf("\nConnecting to %s", ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
  delay(500);
  Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
  Serial.print("\nWiFi connected. IP: ");
  Serial.println(WiFi.localIP());
  } else {
  Serial.println("\nGAGAL WiFi. Cek SSID/password & pastikan hotspot 2.4 GHz.");
  }
}

void reconnect() {
  if (WiFi.status() != WL_CONNECTED) { setup_wifi(); return; }

  String clientId = "ESP32-K8-" + WiFi.macAddress();
  clientId.replace(":", "");

  Serial.print("MQTT connect... ");
  if (client.connect(clientId.c_str())) {
  Serial.println("connected");
  } else {
  Serial.printf("failed, rc=%d (retry 3s)\n", client.state());
  delay(3000);
  }
}

void setup() {
  Serial.begin(115200);
  sensors.begin();
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) setup_wifi();
  if (!client.connected()) reconnect();
  client.loop();

  if (millis() - lastPublish >= PUBLISH_INTERVAL) {
  lastPublish = millis();

   sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);

  if (tempC == DEVICE_DISCONNECTED_C) {
  Serial.println("Sensor DS18B20 tidak terbaca (cek wiring + resistor 4.7k)");
  return;
  }

  float tempF = tempC * 9.0 / 5.0 + 32.0;

  char payload[24];
  snprintf(payload, sizeof(payload), "%.1f,%.1f", tempC, tempF);

  bool ok = client.publish(topic, payload, true);  // retained = true
  Serial.printf("Publish %s -> %s [%s]\n", topic, payload, ok ? "OK" : "GAGAL");
  }
}