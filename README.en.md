# SmartDesk – Smart Study Desk

[Türkçe](README.md) | **English**

**Made by:** [omerfatihozdemir3866-cyber](https://github.com/omerfatihozdemir3866-cyber) · **Category:** Educational Technologies · **Program:** Deneyap Teams Term 2026

SmartDesk is a smart desk system that helps students study in a more regular and productive way.
The desk detects by itself whether the student is sitting at it, counts study time, calls for a break with a sound
when time is up, and measures whether the room is suitable for studying (light, temperature, humidity, noise).
All data is stored in the cloud (Firebase) and can be followed live in the Android app.

---

## The problem

While studying, students:
- cannot keep track of how long they have studied,
- either get tired without any break or stretch the break and lose focus,
- do not notice that they are studying in a dark, noisy or hot room.

Phone-based timers are distracting because they pull the student back to the phone.

## The solution

| Feature | How? |
|---|---|
| **At the desk?** | An HC-SR04 ultrasonic sensor measures the distance to the student, backed up by a PIR motion sensor |
| **Automatic timer** | The study timer starts by itself 5 s after the student sits down and pauses 20 s after they leave |
| **Breaks** | When time is up the buzzer sounds and the break timer starts; if the student returns during the break, it reminds them once a minute |
| **Environment** | Light sensor, DHT22 (temperature/humidity), KY-038 (noise) |
| **Display** | Remaining time, daily total and environment warnings on a 16x2 LCD |
| **Touch control** | TTP223B: short touch to start/pause, hold 3 s and release to reset, hold 7 s to turn off, hold 2 s while off to turn on |
| **Remote on/off** | A red power button at the top of every tab in the app (asks for confirmation) and "Turn on the desk" on the Home tab |
| **Environment log** | One measurement per minute to the SD card as CSV (opens in Excel) and to Firebase; charts are in the app under History. If the internet drops, the records on the SD card are uploaded later |
| **Analysis** | Weekly comparison, noise and focus, and the most productive light and temperature range, in the app |
| **Power-cut recovery** | If the power goes out, the unfinished session stays in memory; the desk offers to continue at start-up |
| **Clock module** | DS1302 with battery: records keep the correct date and time without internet |
| **Cloud** | Firebase Realtime Database: live status, daily summaries, all sessions |
| **Android app** | Live timer, remote control, weekly chart, session history, settings; Turkish or English depending on the phone's language |
| **Works offline** | Without Wi-Fi the desk keeps working on its own with all its features |

The text on the desk's own LCD is in Turkish.

## Screenshots

| Home | History | Settings |
|---|---|---|
| ![Home](docs/ekran_goruntuleri/en/1_home.png) | ![History](docs/ekran_goruntuleri/en/2_history.png) | ![Settings](docs/ekran_goruntuleri/en/3_settings.png) |

## The box (3D printed)

| Assembly | Lid |
|---|---|
| ![Assembly view of the box](Kutu/tasarim/gorseller/montaj_on.png) | ![Top view of the lid](Kutu/tasarim/gorseller/kapak_ust.png) |

The box was designed in OpenSCAD. STL files, print settings and assembly steps: [Kutu/tasarim/README.md](Kutu/tasarim/README.md) (in Turkish)

## Architecture

```
 Sensors (HC-SR04, PIR, light, DHT22, KY-038, TTP223B)
                       │
                       ▼
        Deneyap Kart v2 (ESP32-S3) ──► 16x2 LCD, buzzer
        Core 1: sensors, timer, display
        Core 0: Wi-Fi / cloud
                       │ HTTPS (REST)
                       ▼
        Firebase Realtime Database (europe-west1)
                       │ HTTPS + live stream (SSE)
                       ▼
        SmartDesk Android app
```

## Folders

| Path | Contents |
|---|---|
| [`SmartDesk/`](SmartDesk/) | Main board firmware (`SmartDesk.ino`); secrets live in `gizli.h`, which is not in the repository (example: `gizli.h.ornek`) |
| `SaatTest/`, `SaatAyarla/`, `SDKartTest/` | Test code for the DS1302 clock module and the SD card |
| [`DeneyapProje/`](DeneyapProje/) | Sketch for testing every sensor one by one |
| [`firebase/`](firebase/) | Database security rules and their tests |
| [`SmartDeskApp/`](SmartDeskApp/) | Android app source code (Kotlin + Jetpack Compose) |
| [`Kutu/`](Kutu/) | 3D printed box: OpenSCAD design, STL files, part dimensions, assembly guide |
| [`docs/`](docs/) | Hardware, firmware, Firebase and Android documents (in Turkish) |
| [`SECURITY.md`](SECURITY.md) | Where secrets are kept and the security rules (in Turkish) |

## Quick start

1. Wire the circuit according to the table in [docs/DONANIM.md](docs/DONANIM.md).
2. Test all sensors with `DeneyapProje/DeneyapProje.ino`.
3. Create your own free Firebase project, see [Firebase setup](#firebase-setup).
4. Copy `SmartDesk/gizli.h.ornek` as `gizli.h` and enter your Firebase details. Put your Wi-Fi networks in
   `wifi.txt` on the SD card (example: `SD_Kart_Icerigi/wifi.txt.ornek`).
5. In the Arduino IDE select the **Deneyap Kart v2** board and **Tools → Partition Scheme → Minimal SPIFFS**, then upload `SmartDesk/SmartDesk.ino`.
6. Sign in to GitHub, download the APK from **Actions → latest "Derle" run → SmartDesk-APK-genel** and install it. On first launch, enter your Firebase details and sign in. If it says **"Live"** at the top, the desk and the phone are connected.

## Firebase setup

There is no shared server: everyone who builds the desk uses their own free Firebase project, and nobody else can see the data.

1. In the [Firebase console](https://console.firebase.google.com) create a project, then **Build → Realtime Database → Create Database** in **locked mode**. Copy the database URL.
2. In **Rules**, replace everything with [`firebase/database.rules.json`](firebase/database.rules.json) and publish.
3. In **Build → Authentication**, enable **Email/Password** and add two users, one for the desk and one for the phone. The addresses can be made up (e.g. `desk@smartdesk.local`); choose new, long passwords without `"` or `\`. Under **Settings → User actions**, turn off sign-up.
4. In **Realtime Database → Data**, add `yetkiler/<desk user UID>` = `"masa"` and `yetkiler/<phone user UID>` = `"uygulama"`. These exact words are the roles used by the rules.
5. Copy the **Web API key** from **Project settings → General**.
6. Desk: fill in `FIREBASE_URL`, `FIREBASE_API_KEY`, `MASA_EPOSTA` (desk email) and `MASA_SIFRE` (desk password) in `SmartDesk/gizli.h`.
7. Phone: enter the database URL and API key on first launch, then sign in with the phone user.

To check, open `<database URL>/smartdesk/durum.json` in a browser: it must say `Permission denied`.

## Technologies

- **Hardware:** Deneyap Kart v2 (ESP32-S3), HC-SR04, HC-SR501 type PIR, LDR light module, DHT22 (AM2302), KY-038, TTP223B, active buzzer, 16x2 I2C LCD, DS1302
- **Firmware:** Arduino (C++), FreeRTOS tasks, HTTPS REST client, NTP time sync
- **Cloud:** Google Firebase Realtime Database (free Spark plan)
- **Mobile:** Kotlin, Jetpack Compose, Material 3, live data over Server-Sent Events

## License

Copyright © 2026 [omerfatihozdemir3866-cyber](https://github.com/omerfatihozdemir3866-cyber). **All rights reserved.** See [LICENSE](LICENSE).
