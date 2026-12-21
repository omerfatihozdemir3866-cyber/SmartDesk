# Setup guide

[Türkçe](KURULUM.md) | **English**

This guide is for anyone building a SmartDesk from scratch. Follow it in order; each part ends with what you should see.

There is no shared server. Your data stays in **your own** Firebase project, and nobody else can see it, including the author.

## 1. Preparation

1. Collect the parts listed under *Malzeme listesi* in [DONANIM.md](DONANIM.md#malzeme-listesi) (Turkish; part names are the same, prices are in USD; a full set costs about $45 – 80). There is also an optional [3D printed box](../Enclosure/README.md).
2. Download the project with **Code → Download ZIP** and extract it.
3. Install the Arduino IDE. In the **Boards Manager** install `esp32` by Espressif; the project is built with version 3.3.6.
4. In the **Library Manager** install `LiquidCrystal I2C` (Frank de Brabander), `DHT sensor library` (Adafruit) and `Adafruit Unified Sensor`.

## 2. Circuit

1. With the board unpowered, wire everything according to the [pin table](DONANIM.md#bağlantı-tablosu).
2. The **Echo** pin of the HC-SR04 outputs 5 V and must **not** go straight to the board. Use a divider: Echo → 1 kΩ → D7, and D7 → 2 kΩ → GND.
3. Power the DHT22, TTP223B and DS1302 from 3.3 V, not 5 V.
4. Upload `SensorTest/SensorTest.ino` and test the sensors one by one. The Serial Monitor speed is **115200**.

✅ Sensor values appear in the Serial Monitor.

## 3. Firebase

The free Spark plan is enough; no credit card is needed. Menu names may change over time.

1. In the [Firebase console](https://console.firebase.google.com), choose **Create a project**. Google Analytics is not needed.
2. Choose **Build → Realtime Database → Create Database** (not Firestore), pick the nearest location and start in **locked mode**. Note the URL at the top of the **Data** tab: this is your **database URL**.
3. In the **Rules** tab, replace everything with the contents of [`firebase/database.rules.json`](../firebase/database.rules.json) and press **Publish**.
4. In **Build → Authentication → Sign-in method**, enable **Email/Password**.
5. In **Users → Add user**, add two users: one for the desk, one for the phone. The addresses can be made up (e.g. `demo-desk@example.com`, `demo-phone@example.com`). Do **not** reuse your real email password; choose two long, different passwords without `"` or `\`.
6. In **Settings → User actions**, turn off **Enable create (sign-up)**.
7. In **Realtime Database → Data**, press **+** next to the root and add the roles below. The **User UID** of each account is in the **Users** list. The words `yetkiler`, `masa` and `uygulama` must be written exactly like this:

   ```
   yetkiler/
     <UID of the desk user>:    "masa"
     <UID of the phone user>:   "uygulama"
   ```
8. In **Project settings → General → Your apps**, press the **`</>`** (Web) icon, name the app `SmartDesk`, leave Hosting unticked and press **Register app**. This is only a registration and costs nothing. Note the `apiKey: "..."` value in the code: this is your **Web API key**.

✅ You have a database URL, a Web API key, a desk account and a phone account.

## 4. Board

1. Copy `SmartDesk/gizli.h.ornek` to `gizli.h` in the same folder and fill it in:

   | Line | Value |
   |---|---|
   | `WIFI_ADI`, `WIFI_SIFRE` | Wi-Fi name and password (2.4 GHz only) |
   | `FIREBASE_URL` | Database URL, without `/` at the end |
   | `FIREBASE_API_KEY` | Web API key |
   | `MASA_EPOSTA`, `MASA_SIFRE` | Email and password of the **desk** account |

   Never share `gizli.h`. Git does not upload it.
2. Optional, for several Wi-Fi networks: fill in `SDCardContents/wifi.txt.ornek` and put it in the root of the SD card as `wifi.txt`.
3. Open `SmartDesk/SmartDesk.ino`. In the **Tools** menu choose the **Deneyap Kart v2** board and the **Minimal SPIFFS** partition scheme, pick the port and upload.

   **Other ESP32-S3 boards (e.g. ESP32-S3-DevKitC-1):** choose **ESP32S3 Dev Module**. `SmartDesk/KartPinleri.h` detects the board and maps the code's D-names to the same GPIOs as the Deneyap Kart v2 (see the GPIO column in [DONANIM.md](DONANIM.md#bağlantı-tablosu)); the LCD is started on GPIO47 / GPIO21. With **USB CDC On Boot** disabled (the default) the Serial Monitor works on the **UART** port; enabled, on the **USB** port. An optional microSD module goes on GPIO13 (CLK), GPIO12 (CMD) and GPIO14 (DATA0). Boards that are not ESP32-S3 stop with a clear compile error.

✅ The Serial Monitor (115200) shows `[Kimlik] Firebase girisi tamam`, which means "Firebase sign-in OK".

## 5. App

1. Open this page **on your phone** and tap **[Download SmartDesk-genel.apk](https://github.com/omerfatihozdemir3866-cyber/SmartDesk/releases/latest/download/SmartDesk-genel.apk)**. Android 8 or newer is required. To find it by hand: project page → **Releases** → the latest release → **Assets** → `SmartDesk-genel.apk`.
2. Open the downloaded file, allow installing from unknown sources if asked, and press **Install**. If an older SmartDesk version blocks the installation, remove it first.
3. On first launch enter the **database URL** and the **Web API key**.
4. Sign in with the **phone** account, not the desk account.

✅ With the desk switched on, the app shows **Live** at the top.

## 6. Final check

1. In the app, press **Settings → Test the desk**: the desk must beep.
2. Sit at the desk: the study timer starts after about 5 seconds.
3. Open `<your database URL>/smartdesk/durum.json` in a browser: it must say `Permission denied`. If you can see data, your database is public; go back to step 3 of the Firebase part.

## Troubleshooting

| Symptom | Check |
|---|---|
| Nothing on the LCD | Turn the contrast screw on the back of the I2C module |
| "Sketch too big" while uploading | The **Minimal SPIFFS** partition scheme is not selected |
| Board prints `Giris yapilamadi (400)` | Wrong desk email, password or API key, or Email/Password is not enabled |
| Board prints `Kurallar reddetti` | Wrong desk UID, or the role is not exactly `"masa"` |
| App signs in but never shows **Live** | The phone user's UID was not added as `"uygulama"` |
| App says no database was found | The URL is incomplete, or Firestore was created instead of Realtime Database |
| App says the desk is offline | The board is off or has no Wi-Fi; look at the Serial Monitor |
