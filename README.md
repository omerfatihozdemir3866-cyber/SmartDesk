# SmartDesk – Smart Study Desk

[Türkçe](README.tr.md) | **English**

**Made by:** [omerfatihozdemir3866-cyber](https://github.com/omerfatihozdemir3866-cyber) · **Category:** Educational Technologies · **Program:** Deneyap Teams Term 2026

SmartDesk is a smart desk system that helps students study in a more regular and productive way.
The desk detects by itself whether the student is sitting at it, counts study time, calls for a break with a sound
when time is up, and measures whether the room is suitable for studying (light, temperature, humidity, noise).
All data is stored in the cloud (Firebase) and can be followed live in the Android app.

> 🛠️ **Want to build your own SmartDesk?** Step by step: **[Setup guide](docs/SETUP.md)**
>
> **Android app:** **[Download the APK](https://github.com/omerfatihozdemir3866-cyber/SmartDesk/releases/latest/download/SmartDesk-genel.apk)** (Android 8+)

**Project site:** **[https://omerfatihozdemir3866-cyber.github.io/SmartDesk/](https://omerfatihozdemir3866-cyber.github.io/SmartDesk/)** · **Full build on Hackster:** **[SmartDesk on Hackster.io](https://www.hackster.io/omerfatihozdemir3866/smartdesk-a-study-timer-that-knows-when-you-sit-down-8ff185)** · **3D-printable case:** **[Printables](https://www.printables.com/model/1969762-smartdesk-esp32-s3-study-timer-enclosure-with-lcd)** · **[Thingiverse](https://www.thingiverse.com/thing:7456776)**

## Video

A 70-second tour of the desk and the Android app. [English](https://youtu.be/PzjOwZGT9wM) · [Türkçe](https://youtu.be/aQfQR2kGGzE) · Vertical version for phones: [English](https://youtube.com/shorts/6bzlOQZGe_4) · [Türkçe](https://youtube.com/shorts/pzMehXC0nKU)

<a href="https://youtu.be/PzjOwZGT9wM"><img src="https://img.youtube.com/vi/PzjOwZGT9wM/maxresdefault.jpg" width="400" alt="SmartDesk demo video (English)"></a> <a href="https://youtu.be/aQfQR2kGGzE"><img src="https://img.youtube.com/vi/aQfQR2kGGzE/maxresdefault.jpg" width="400" alt="SmartDesk tanıtım videosu (Türkçe)"></a>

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
| **Power-cut recovery** | If the power goes out, the unfinished session stays on the SD card (or in the board's own memory if there is no card); the desk offers to continue at start-up |
| **Clock module** | DS1302 with battery: records keep the correct date and time without internet |
| **Cloud** | Firebase Realtime Database: live status, daily summaries, all sessions |
| **Android app** | Live timer, remote control, weekly chart, session history, settings; Turkish or English depending on the phone's language (can be changed in the app) |
| **Works offline** | Without Wi-Fi the desk keeps working on its own with all its features |

The desk's own LCD shows English by default; switch it to Turkish in the app (**Settings → LCD language**). The app checks GitHub for new versions and can download and install them itself (**Settings → Check for updates**).

## Screenshots

| Home | History | Settings |
|---|---|---|
| ![Home](docs/screenshots/en/1_home.png) | ![History](docs/screenshots/en/2_history.png) | ![Settings](docs/screenshots/en/3_settings.png) |

## The box (3D printed)

| Assembly | Lid |
|---|---|
| ![Assembly view of the box](Enclosure/design/images/montaj_on.png) | ![Top view of the lid](Enclosure/design/images/kapak_ust.png) |

The box was designed in OpenSCAD. STL files, print settings and assembly steps: [Enclosure/design/README.md](Enclosure/design/README.md) (in Turkish)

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
| [`RTCTest/`](RTCTest/), [`RTCSetup/`](RTCSetup/), [`SDCardTest/`](SDCardTest/) | Test code for the DS1302 clock module and the SD card |
| [`SensorTest/`](SensorTest/) | Sketch for testing every sensor one by one |
| [`firebase/`](firebase/) | Database security rules and their tests |
| [`SmartDeskApp/`](SmartDeskApp/) | Android app source code (Kotlin + Jetpack Compose) |
| [`Enclosure/`](Enclosure/) | 3D printed box: OpenSCAD design, STL files, [3D models of the modules](Enclosure/modules/), part dimensions, assembly guide |
| [`SDCardContents/`](SDCardContents/) | Sample Wi-Fi configuration for the microSD card |
| [`tests/`](tests/) | SD card synchronization tests |
| [`docs/SETUP.md`](docs/SETUP.md) | **Setup guide from scratch** |
| [`docs/`](docs/) | Hardware, firmware, Firebase and Android documents (in Turkish) |
| [`SECURITY.md`](SECURITY.md) | Where secrets are kept and the security rules (in Turkish) |

## Setup

All steps are in the **[setup guide](docs/SETUP.md)**: circuit, your own free Firebase project, board settings, the app and troubleshooting.

## Technologies

- **Hardware:** Deneyap Kart v2 (ESP32-S3), HC-SR04, HC-SR501 type PIR, LDR light module, DHT22 (AM2302), KY-038, TTP223B, active buzzer, 16x2 I2C LCD, DS1302
- **Cost:** about **$45 – 80** for a full set (3D printed box and microSD included); itemised prices in the [parts list](docs/DONANIM.md#malzeme-listesi) (in Turkish)
- **Firmware:** Arduino (C++), FreeRTOS tasks, HTTPS REST client, NTP time sync
- **Cloud:** Google Firebase Realtime Database (free Spark plan)
- **Mobile:** Kotlin, Jetpack Compose, Material 3, live data over Server-Sent Events

## License

Copyright © 2026 [omerfatihozdemir3866-cyber](https://github.com/omerfatihozdemir3866-cyber). **All rights reserved**, except the STL files in [`Enclosure/design/stl`](Enclosure/design/stl) and [`Enclosure/modules`](Enclosure/modules), which are licensed under [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/) (the Deneyap Kart model: [LGPL-2.1](Enclosure/modules/LICENSE-LGPL-2.1.txt)). See [LICENSE](LICENSE).
