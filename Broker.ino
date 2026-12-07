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

// HTML
<!DOCTYPE html>
<html lang="id">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Smart Health Dashboard - Premium Pink Edition</title>
    <style>
        :root {
            --pink-primary: #ec4899;
            --pink-light: #fbcfe8;
            --pink-bg: #fdf2f8;
            --pink-dark: #be185d;
            --success-color: #10b981;
            --warning-color: #f59e0b;
            --danger-color: #ef4444;
        }
        * { box-sizing: border-box; margin: 0; padding: 0; font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; }
        body { background-color: var(--pink-bg); min-height: 100vh; display: flex; align-items: center; justify-content: center; padding: 20px; }
        .container { background: white; width: 100%; max-width: 600px; border-radius: 24px; box-shadow: 0 15px 35px rgba(236, 72, 153, 0.15); border: 2px solid var(--pink-light); padding: 35px; position: relative; }
        .header-title { text-align: center; color: var(--pink-dark); margin-bottom: 20px; font-size: 22px; font-weight: 800; letter-spacing: 0.5px; }
        .url-box { width: 100%; padding: 12px 15px; border: 2px solid var(--pink-light); border-radius: 12px; background-color: #fffafc; color: var(--pink-dark); font-family: monospace; font-size: 14px; margin-bottom: 25px; outline: none; transition: all 0.3s; }
        .url-box:focus { border-color: var(--pink-primary); box-shadow: 0 0 0 3px rgba(236, 72, 153, 0.2); }
        .grid-form { display: grid; grid-template-columns: 90px 1fr auto; gap: 18px 12px; align-items: center; margin-bottom: 25px; }
        label { font-weight: 700; color: var(--pink-dark); font-size: 14px; }
        input[type="text"] { padding: 11px 14px; border: 2px solid var(--pink-light); border-radius: 12px; outline: none; font-size: 14px; transition: border 0.3s; }
        input[type="text"]:focus { border-color: var(--pink-primary); }
        .sensor-container { display: flex; align-items: center; justify-content: space-between; padding: 10px 15px; background-color: #fff1f2; border: 2px solid var(--pink-light); border-radius: 12px; transition: all 0.5s ease; }
        .sensor-value { font-weight: 800; font-family: monospace; color: var(--pink-dark); font-size: 16px; }
        .heart-icon { color: var(--pink-primary); font-size: 18px; display: inline-block; }
        @keyframes pulse { 0% { transform: scale(1); } 30% { transform: scale(1.3); } 60% { transform: scale(1.1); } 80% { transform: scale(1.4); } 100% { transform: scale(1); } }
        .status-badge { padding: 6px 12px; border-radius: 8px; font-size: 11px; font-weight: 700; text-transform: uppercase; color: white; background-color: #9ca3af; transition: all 0.5s ease; text-align: center; display: inline-block; min-width: 100px; }
        .bg-normal { background-color: #fff1f2; border-color: var(--pink-light); }
        .bg-warning { background-color: #fef3c7; border-color: #fde68a; }
        .bg-danger { background-color: #fee2e2; border-color: #fca5a5; }
        .badge-normal { background-color: var(--success-color); }
        .badge-warning { background-color: var(--warning-color); }
        .badge-danger { background-color: var(--danger-color); animation: flash 1s infinite alternate; }
        @keyframes flash { from { opacity: 1; } to { opacity: 0.6; } }
        .btn { background-color: var(--pink-primary); color: white; border: none; padding: 11px 20px; border-radius: 12px; font-weight: 700; font-size: 13px; cursor: pointer; transition: all 0.2s; box-shadow: 0 4px 6px rgba(236, 72, 153, 0.2); }
        .btn:hover { background-color: var(--pink-dark); transform: translateY(-1px); }
        .btn-bluetooth { background-color: #6366f1; box-shadow: 0 4px 6px rgba(99, 102, 241, 0.2); }
        .btn-bluetooth:hover { background-color: #4f46e5; }
        .table-wrapper { border-radius: 16px; overflow: hidden; border: 2px solid var(--pink-light); margin-bottom: 25px; box-shadow: 0 4px 12px rgba(0,0,0,0.02); max-height: 260px; overflow-y: auto; }
        table { width: 100%; border-collapse: collapse; text-align: center; font-size: 13px; }
        th { background-color: #fce7f3; color: var(--pink-dark); padding: 14px 10px; font-weight: 700; border-bottom: 2px solid var(--pink-light); position: sticky; top: 0; }
        td { padding: 12px 10px; background-color: white; color: #4b5563; border-bottom: 1px solid #f3f4f6; }
        tr:last-child td { border-bottom: none; }
        .placeholder-text { color: #d1d5db; font-weight: bold; letter-spacing: 2px; }
        .table-status { font-weight: 700; font-size: 12px; }
        .text-success { color: var(--success-color); }
        .text-warning { color: var(--warning-color); }
        .text-danger { color: var(--danger-color); }
        .actions-footer { display: flex; justify-content: flex-end; }
    </style>
</head>
<body>

    <div class="container">
        <h1 class="header-title">🌸 Smart Health Dashboard</h1>

        <input type="text" id="esp-url" value="https://111.111.11.11" placeholder="https://..." class="url-box">

        <div class="grid-form">
            <label for="input-nama">Nama Psn</label>
            <input type="text" id="input-nama" placeholder="Nama pasien...">
            <button id="btn-bluetooth" class="btn btn-bluetooth">Connect Bluetooth</button>

            <label>Heart Rate</label>
            <div id="container-hr" class="sensor-container">
                <span id="val-hr" class="sensor-value">-- bpm</span>
                <span id="icon-heart" class="heart-icon">♥</span>
            </div>
            <span id="badge-hr" class="status-badge">No Data</span>

            <label>Suhu Tubuh</label>
            <div id="container-temp" class="sensor-container">
                <span id="val-temp" class="sensor-value">-- °C</span>
                <span>🌡️</span>
            </div>
            <button id="btn-save" class="btn">Save Data</button>
        </div>

        <div class="table-wrapper">
            <table>
                <thead>
                    <tr>
                        <th style="border-right: 1px solid var(--pink-light); width: 20%;">Waktu</th>
                        <th style="border-right: 1px solid var(--pink-light); width: 25%;">Nama</th>
                        <th style="border-right: 1px solid var(--pink-light); width: 18%;">HR</th>
                        <th style="border-right: 1px solid var(--pink-light); width: 18%;">Suhu</th>
                        <th style="width: 21%;">Keterangan</th>
                    </tr>
                </thead>
                <tbody id="table-body">
                    <tr class="placeholder-text">
                        <td style="border-right: 1px solid #f3f4f6;">. . . .</td>
                        <td style="border-right: 1px solid #f3f4f6;">. . . .</td>
                        <td style="border-right: 1px solid #f3f4f6;">. . . .</td>
                        <td style="border-right: 1px solid #f3f4f6;">. . . .</td>
                        <td>. . . .</td>
                    </tr>
                </tbody>
            </table>
        </div>

        <div class="actions-footer">
            <button id="btn-download" class="btn">Download Log (.CSV)</button>
        </div>
    </div>

    <script>
        const btnSave = document.getElementById('btn-save');
        const btnDownload = document.getElementById('btn-download');
        const btnBluetooth = document.getElementById('btn-bluetooth');
        const tableBody = document.getElementById('table-body');
        const inputNama = document.getElementById('input-nama');

        const valHR = document.getElementById('val-hr');
        const valTemp = document.getElementById('val-temp');
        const badgeHR = document.getElementById('badge-hr');
        const containerHR = document.getElementById('container-hr');
        const containerTemp = document.getElementById('container-temp');
        const iconHeart = document.getElementById('icon-heart');

        let savedData = [];
        let initialClear = true;

        let currentHR = 0;
        let currentTemp = 0.0;

        // true = data acak (simulasi); false = data dari Bluetooth sungguhan
        let useSimulation = true;

        function analisisKesehatan(hr, temp) {
            if (hr < 50 || hr > 120 || temp < 35.0 || temp > 38.5) {
                return { text: "Kritis 🚨", class: "danger", textClass: "text-danger" };
            }
            if ((hr >= 50 && hr < 60) || (hr > 100 && hr <= 120) || (temp >= 35.0 && temp < 36.1) || (temp > 37.2 && temp <= 38.5)) {
                return { text: "Kurang Sehat ⚠️", class: "warning", textClass: "text-warning" };
            }
            return { text: "Sehat 💖", class: "normal", textClass: "text-success" };
        }

        /* ---------- Generator data acak (random walk) ---------- */
        function randomBetween(min, max) {
            return Math.random() * (max - min) + min;
        }
        function clamp(v, min, max) {
            return Math.min(max, Math.max(min, v));
        }

        function generateRandomData() {
            if (currentHR === 0) {
                currentHR = Math.round(randomBetween(65, 85));
                currentTemp = randomBetween(36.3, 36.9);
            }

            currentHR += randomBetween(-3, 3);
            currentTemp += randomBetween(-0.1, 0.1);

            // Lonjakan sesekali agar status Kurang Sehat / Kritis bisa teruji
            if (Math.random() < 0.05) currentHR += randomBetween(15, 40);
            if (Math.random() < 0.03) currentTemp += randomBetween(0.8, 1.6);

            // Tarik pelan-pelan kembali ke kondisi normal
            currentHR += (75 - currentHR) * 0.08;
            currentTemp += (36.6 - currentTemp) * 0.08;

            currentHR = clamp(Math.round(currentHR), 40, 150);
            currentTemp = clamp(currentTemp, 34.5, 40.0);
        }

        /* ---------- Update tampilan ---------- */
        function updateDisplay() {
            valHR.textContent = currentHR + " bpm";
            valTemp.textContent = currentTemp.toFixed(1) + " °C";

            const status = analisisKesehatan(currentHR, currentTemp);

            [containerHR, containerTemp].forEach(el => {
                el.classList.remove('bg-normal', 'bg-warning', 'bg-danger');
                el.classList.add('bg-' + status.class);
            });

            badgeHR.textContent = status.text;
            badgeHR.classList.remove('badge-normal', 'badge-warning', 'badge-danger');
            badgeHR.classList.add('badge-' + status.class);

            iconHeart.style.animation = `pulse ${(60 / currentHR).toFixed(2)}s infinite`;
        }

        setInterval(() => {
            if (useSimulation) {
                generateRandomData();
                updateDisplay();
            }
        }, 1000);

        /* ---------- Simpan data ke tabel ---------- */
        btnSave.addEventListener('click', () => {
            if (currentHR === 0) {
                alert("Belum ada data sensor.");
                return;
            }
            const nama = inputNama.value.trim() || "Anonim";
            const waktu = new Date().toLocaleTimeString('id-ID');
            const status = analisisKesehatan(currentHR, currentTemp);

            savedData.push({
                waktu, nama,
                hr: currentHR,
                suhu: currentTemp.toFixed(1),
                keterangan: status.text
            });

            if (initialClear) {
                tableBody.innerHTML = "";
                initialClear = false;
            }

            const row = document.createElement('tr');
            [waktu, nama, currentHR + " bpm", currentTemp.toFixed(1) + " °C"].forEach(t => {
                const td = document.createElement('td');
                td.textContent = t;
                td.style.borderRight = "1px solid #f3f4f6";
                row.appendChild(td);
            });
            const tdStatus = document.createElement('td');
            tdStatus.textContent = status.text;
            tdStatus.className = "table-status " + status.textClass;
            row.appendChild(tdStatus);

            tableBody.appendChild(row);
            row.scrollIntoView({ block: "nearest" });
        });

        /* ---------- Download CSV ---------- */
        btnDownload.addEventListener('click', () => {
            if (savedData.length === 0) {
                alert("Belum ada data yang disimpan.");
                return;
            }
            const esc = v => `"${String(v).replace(/"/g, '""')}"`;
            let csv = "Waktu,Nama,HR (bpm),Suhu (C),Keterangan\n";
            savedData.forEach(d => {
                csv += [d.waktu, d.nama, d.hr, d.suhu, d.keterangan].map(esc).join(",") + "\n";
            });

            const blob = new Blob(["\uFEFF" + csv], { type: "text/csv;charset=utf-8;" });
            const a = document.createElement('a');
            a.href = URL.createObjectURL(blob);
            a.download = "log_kesehatan.csv";
            a.click();
            URL.revokeObjectURL(a.href);
        });

        /* ---------- Bluetooth (Heart Rate Service standar) ---------- */
        btnBluetooth.addEventListener('click', async () => {
            if (!navigator.bluetooth) {
                alert("Browser ini tidak mendukung Web Bluetooth. Tetap memakai data acak.");
                return;
            }
            try {
                const device = await navigator.bluetooth.requestDevice({
                    filters: [{ services: ['heart_rate'] }]
                });
                const server = await device.gatt.connect();
                const service = await server.getPrimaryService('heart_rate');
                const char = await service.getCharacteristic('heart_rate_measurement');
                await char.startNotifications();
                char.addEventListener('characteristicvaluechanged', e => {
                    const v = e.target.value;
                    const is16bit = v.getUint8(0) & 0x01;
                    currentHR = is16bit ? v.getUint16(1, true) : v.getUint8(1);
                    updateDisplay();
                });
                useSimulation = false;
                btnBluetooth.textContent = "Terhubung ✓";
            } catch (err) {
                console.error(err);
                useSimulation = true;
            }
        });
    </script>
</body>
</html>
