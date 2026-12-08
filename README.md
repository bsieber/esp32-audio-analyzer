# ESP32-S3 Audio Spectrum & Event Analyzer

Echtzeit-Audiospektrum- und Ereignis-Analyse-System für den ESP32-S3 mit digitalem I2S MEMS-Mikrofon (INMP441), integrierter FFT, pegelbasierten Mustererkennungsregeln, MQTT-Anbindung und responsivem Webinterface mit WebSocket-Livestreaming.

---

## 🌟 Funktionsumfang

- **I2S DMA Audio-Abtastung:** Kontinuierliche Abtastung über den ESP-IDF 5 Standard I2S-Treiber (`driver/i2s_std.h`) bei 16 kHz Abtastrate (24-in-32-Bit Philips Standard).
- **Signalaufbereitung:** Digitaler IIR DC-Blocker Filter erster Ordnung zur Beseitigung von Gleichspannungsversatz des Mikrofons.
- **Echtzeit-Pegel:** Berechnung des echten quadratischen Mittelwerts (RMS) und logarithmischer dBFS-Wert (-90 dBFS bis 0 dBFS).
- **FFT & Spektralanalyse:** 512-Punkte-FFT mit Hann-Fensterung (`arduinoFFT 2.0.4`), aufgeteilt in 8 standardisierte Frequenzbänder (Sub-Bass bis Brilliance) sowie Peak-Frequenzerkennung.
- **Mustererkennung / Rule Engine:** Bis zu 4 unabhängige Erkennungsregeln basierend auf Schwellwerten zweier Frequenzbänder, Mindestpegel in dBFS und Hysterese-/Treffer-Entprellung (z. B. zur Erkennung von Waschmaschinen, Pumpen oder Alarmen).
- **Dual-Core FreeRTOS Architektur:** 
  - *Core 1:* Priorisierter Task für unterbrechungsfreie Audioaufnahme, Filterung und FFT.
  - *Core 0:* Netzwerkstack, Webserver, WebSocket-Streaming und MQTT-Kommunikation.
- **Web-Dashboard (100% offline):** Im Flash eingebettete Single Page Application (HTML5 Canvas Spektrumanalysator, dBFS-Anzeige, interaktive Konfiguration für WLAN, MQTT, Audio-Pins und Regeln).
- **Access-Point Fallback & Captive Portal:** Startet bei fehlender WLAN-Verbindung automatisch einen eigenen Hotspot (`ESP32-AudioSensor-AP`) mit DNS-Umleitung zur Ersteinrichtung.
- **MQTT Integration:** Flacher, nicht-verschachtelter JSON-Payload (kompatibel mit Home Assistant, Node-RED, ioBroker etc.).

---

## 🔌 Hardware-Verkabelung (ESP32-S3 an INMP441)

| INMP441 Pin | ESP32-S3 Pin | Funktion |
| :--- | :--- | :--- |
| **VDD** | **3.3V** | Betriebsspannung (Achtung: Nur 3.3V, nicht 5V!) |
| **GND** | **GND** | Masse |
| **SD** | **GPIO 6** | I2S Serial Data (DIN) |
| **WS** | **GPIO 5** | I2S Word Select / LRCLK |
| **SCK** | **GPIO 4** | I2S Bit Clock / BCLK |
| **L/R** | **GND** | Linker Audiokanal (Mono-Betrieb) |

> **Hinweis zur Pinwahl:** Die Pins GPIO 4, 5 und 6 meiden Strapping-Pins (GPIO 0, 45, 46), native USB-Pins (GPIO 19, 20), UART0 (GPIO 43, 44) sowie interne Octal-Flash/PSRAM-Leitungen (GPIO 26-37).

---

## 📊 Frequenzbänder (bei 16 kHz Abtastrate)

| Band-Index | Bezeichnung | Frequenzbereich |
| :---: | :--- | :--- |
| `band_0` | Sub-Bass | 20 Hz – 100 Hz |
| `band_1` | Bass | 100 Hz – 250 Hz |
| `band_2` | Low-Mid | 250 Hz – 500 Hz |
| `band_3` | Mid | 500 Hz – 1.000 Hz |
| `band_4` | High-Mid | 1.000 Hz – 2.000 Hz |
| `band_5` | Presence | 2.000 Hz – 4.000 Hz |
| `band_6` | High | 4.000 Hz – 6.000 Hz |
| `band_7` | Brilliance | 6.000 Hz – 8.000 Hz |

---

## 📡 MQTT Payload-Format

Die MQTT-Nachrichten werden zyklisch (Standard: alle 300 ms) auf dem konfigurierten Topic publiziert. Der Payload ist vollständig flach strukturiert:

```json
{
  "uptime_s": 42,
  "rms": 0.0014,
  "dbfs": -56.9,
  "peak_freq_hz": 125.0,
  "peak_mag": 0.08,
  "band_0": 0.012,
  "band_1": 0.045,
  "band_2": 0.030,
  "band_3": 0.008,
  "band_4": 0.002,
  "band_5": 0.000,
  "band_6": 0.000,
  "band_7": 0.000,
  "band_sub_bass": 0.012,
  "band_bass": 0.045,
  "band_low_mid": 0.030,
  "band_mid": 0.008,
  "band_high_mid": 0.002,
  "band_presence": 0.000,
  "band_high": 0.000,
  "band_brilliance": 0.000,
  "Waschmaschine": false
}
```

---

## 🛠️ Bauen und Flashen mit arduino-cli

### Benötigte Bibliotheken
```bash
arduino-cli lib install arduinoFFT
arduino-cli lib install ArduinoJson
arduino-cli lib install PubSubClient
arduino-cli lib install ESPAsyncWebServer
arduino-cli lib install AsyncTCP
```

### Kompilieren
```bash
arduino-cli compile --fqbn esp32:esp32:esp32s3 .
```

### Hochladen
```bash
arduino-cli upload -p /dev/ttyACM0 --fqbn esp32:esp32:esp32s3 .
```

---

## ⚙️ Ersteinrichtung

1. Nach dem ersten Start erzeugt der ESP32 einen WLAN-Access-Point:
   - **SSID:** `ESP32-AudioSensor-AP`
   - **Passwort:** `12345678`
   - **IP-Adresse:** `192.168.4.1`
2. Nach dem Verbinden öffnet sich das Captive Portal automatisch (oder im Browser unter `http://192.168.4.1` aufrufen).
3. Tragen Sie Ihr lokales WLAN, die MQTT-Brokerdaten und optionale Musterregeln ein und klicken Sie auf **Speichern**.
4. Sämtliche Einstellungen werden im NVS-Flash dauerhaft gespeichert.

---

## 👤 Autor

**Benjamin Sieber-Seidel**  
E-Mail: [bsieber86@gmail.com](mailto:bsieber86@gmail.com)  
GitHub: [@bsieber](https://github.com/bsieber)

---

## ⚖️ Lizenz (Ethical Open Source)

Copyright (c) 2026 Benjamin Sieber-Seidel ([https://github.com/bsieber](https://github.com/bsieber))

Diese Software wird in der Überzeugung bereitgestellt, dass Wissen, Technologie und Zusammenarbeit allen Menschen zugutekommen sollten. Sie soll dazu beitragen, praktische Probleme zu lösen, Innovation zu fördern und technische Lösungen möglichst vielen Menschen zugänglich zu machen.

Die Nutzung, Veränderung, Weitergabe und kommerzielle Verwendung dieser Software ist ausdrücklich erwünscht, sofern sie im Einklang mit den Grundsätzen von Menschenwürde, Demokratie, Rechtsstaatlichkeit, Offenheit, Gleichberechtigung und wissenschaftlich fundiertem Handeln erfolgt.

Von der Nutzung ausgeschlossen sind Organisationen, Unternehmen, Gruppierungen oder Einzelpersonen, die von zuständigen Gerichten oder Verfassungsschutzbehörden als extremistisch oder verfassungsfeindlich eingestuft werden oder deren Tätigkeit auf Diskriminierung, Ausgrenzung, Hass, die Einschränkung grundlegender Freiheitsrechte oder die Verletzung von Menschenrechten abzielt.

Vollständige Lizenzbedingungen siehe [`LICENSE`](LICENSE).
