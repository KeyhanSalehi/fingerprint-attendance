<div align="center">

# 🕒 Fingerprint Time & Attendance System

**A complete, open-source biometric attendance terminal — from hardware to firmware to a live web dashboard.**

Touch a finger to the sensor → the device recognizes the employee → the punch flies over Wi-Fi to a PC → it appears instantly on a web dashboard and is saved to CSV.

<br>

![Platform](https://img.shields.io/badge/MCU-ESP8266-E7352C?style=for-the-badge&logo=espressif&logoColor=white)
![Framework](https://img.shields.io/badge/Firmware-Arduino%20C++-00979D?style=for-the-badge&logo=arduino&logoColor=white)
![Backend](https://img.shields.io/badge/Backend-Python%20%2F%20Flask-000000?style=for-the-badge&logo=flask&logoColor=white)
![Frontend](https://img.shields.io/badge/Dashboard-HTML%2FJS-f7df1e?style=for-the-badge&logo=javascript&logoColor=black)
![License](https://img.shields.io/badge/License-MIT-22c55e?style=for-the-badge)

<br>

> ⚡ **Built in a single day** — hardware bring-up, modular firmware, networking, a Flask backend, and a live web dashboard, all designed and implemented in one sitting.

</div>

---

## 📖 Table of Contents

1. [What this project is](#-what-this-project-is)
2. [How it works (the big picture)](#-how-it-works-the-big-picture)
3. [Hardware](#-hardware)
4. [Wiring it up](#-wiring-it-up)
5. [The firmware, explained module by module](#-the-firmware-explained-module-by-module)
6. [The backend & web dashboard](#-the-backend--web-dashboard)
7. [Build & run — step by step](#-build--run--step-by-step)
8. [Using the device](#-using-the-device)
9. [Troubleshooting (lessons learned)](#-troubleshooting-lessons-learned)
10. [Project structure](#-project-structure)
11. [Roadmap](#-roadmap)
12. [License & author](#-license--author)

---

## 🎯 What this project is

This is a **time-clock for a workplace**, like the ones employees use to record when they arrive and leave — except this one is **built from scratch**, fully open source, and you can understand every line.

It is made of **three cooperating pieces**:

| Piece | Lives on | Job |
|-------|----------|-----|
| **The terminal** | An ESP8266 microcontroller | Reads fingerprints, shows a menu on a tiny screen, beeps, and sends each scan over Wi-Fi. |
| **The backend** | Your PC (Python/Flask) | Receives scans, gives each one a timestamp, saves them to a CSV file, and keeps a list of users. |
| **The dashboard** | A web browser | Shows who is currently clocked in, the full history, and lets you name/manage users — updating live. |

This README is written as a **tutorial**: even with no prior embedded or web experience, you can read top to bottom and understand *why* each decision was made.

---

## 🔭 How it works (the big picture)

```
  ┌──────────────────────────────┐                         ┌───────────────────────────┐
  │      ESP8266 Terminal        │      Wi-Fi (HTTP POST)   │        Your PC            │
  │                              │      JSON payload        │                           │
  │  Fingerprint ─┐              │   ───────────────────►   │   Flask server (server.py)│
  │  Keypad ──────┤              │  {                       │      │                    │
  │  OLED   ◄─────┤  App (state  │    "fingerprint_ID": 3,  │      ├── attendance_log.csv│
  │  Buzzer ◄─────┘   machine)   │    "action": "clock_in"  │      ├── users.csv         │
  │                              │  }                       │      └── Web Dashboard ────┼──► Browser
  └──────────────────────────────┘                         └───────────────────────────┘
```

**The flow of a single scan:**

1. You pick **Clock In** or **Clock Out** on the keypad and place your finger.
2. The fingerprint sensor compares your print against the ones stored in its own memory and returns a numeric **ID** (e.g. `3`).
3. The firmware plays a success chime and sends a tiny **JSON message** over Wi-Fi:
   ```json
   { "device_id": "TERMINAL-01", "fingerprint_ID": 3, "action": "clock_in" }
   ```
4. The Flask server **timestamps** it, appends a row to `attendance_log.csv`, and remembers it.
5. The **web dashboard** (which refreshes every 3 seconds) shows the new punch and updates the "Currently In" count.

> 💡 **Why Wi-Fi and not a cable?** The terminal and the PC just need to be on the **same network**. No special drivers, no USB data link — the device talks plain HTTP, the same protocol your browser uses.

---

## 🧰 Hardware

| Part | What it does | Why this part |
|------|--------------|---------------|
| **ESP8266 (NodeMCU)** | The brain. Runs the firmware, has built-in Wi-Fi. | Cheap, Wi-Fi included, huge community support. |
| **AS608 fingerprint sensor** | Captures and matches fingerprints; stores templates in its own flash. | Does the hard biometric math on-board, so the MCU just asks "who is this?" |
| **SSD1306 0.96" OLED** | The screen — shows menus and status. | Crisp, tiny, talks over 2 wires (I²C). |
| **1×4 keypad (4 buttons)** | Navigation: Up / Down / OK / Back. | Simple, no library needed. |
| **Active buzzer** | Audible feedback (beeps, chimes, errors). | Confirms actions without looking at the screen. |

### 📸 The real device

<div align="center">

![Assembled device](device.jpg)

*The assembled terminal.*

![Wiring schematic](shematic.jpeg)

*The wiring schematic.*

</div>

---

## 🔌 Wiring it up

The ESP8266 talks to its peripherals over a few different "languages" (buses):

- **I²C** (2 wires, shared) → the OLED screen.
- **Serial / UART** (2 wires) → the fingerprint sensor.
- **Plain digital pins** → the buttons and the buzzer.

| Signal | ESP8266 Pin | Notes |
|--------|-------------|-------|
| OLED **SDA** | GPIO4 (D2) | I²C data |
| OLED **SCL** | GPIO5 (D1) | I²C clock |
| Fingerprint **RX** (ESP receives) | GPIO13 (D7) | connect to sensor **TX** |
| Fingerprint **TX** (ESP sends) | GPIO15 (D8) | connect to sensor **RX** |
| Buzzer | GPIO12 (D6) | drive HIGH = sound |
| Key **OK** | GPIO14 (D5) | active-LOW, internal pull-up |
| Key **Back** | GPIO2 (D4) | active-LOW |
| Key **Up** | GPIO10 (SD3) | active-LOW |
| Key **Down** | GPIO0 (D3) | active-LOW |

> ⚠️ **ESP8266 "gotcha" pins (important!):** Some pins have special jobs at power-on (called *strapping pins*). **GPIO0, GPIO2, GPIO15** must be at the right level while the chip boots, and **GPIO9/GPIO10** are connected to the flash chip on many modules. If a button is held during boot, or wired to the wrong pin, the board may refuse to start. If you change pins, prefer the "safe" ones (GPIO4, 5, 12, 13, 14) and keep buttons released at power-up. All pin numbers live in **one file** — [`src/Config/Config.h`](src/Config/Config.h) — so you only edit them in one place.

### The fingerprint sensor connection in plain English
Serial communication is just **two wires crossing over**: one side's "talk" wire (TX) goes to the other side's "listen" wire (RX). So **sensor TX → ESP RX**, and **sensor RX → ESP TX**. Power it from **3.3 V**.

---

## 🧩 The firmware, explained module by module

The firmware is written in **C++ for the Arduino framework**. Instead of one giant file, it's split into **one folder per responsibility** under `src/`. This is the single most important design decision in the project — it keeps each concern isolated and easy to debug.

> 🛈 **Arduino tip:** the Arduino IDE only compiles code that sits in the sketch root **or inside a folder literally named `src/`**. That's why every module lives under `src/` — otherwise the IDE would silently ignore the `.cpp` files.

Each module is a pair of files:
- a **`.h` header** → *what the module offers* (its public functions),
- a **`.cpp` source** → *how it does it* (the implementation).

### 1. `Config/` — one place for every setting
Holds all the `#define`s: pin numbers, Wi-Fi name/password, and the PC server address. **You only edit this file to adapt the project to your setup.** Nothing else hard-codes a pin or a credential.

```c
#define WIFI_SSID      "YOUR_WIFI"
#define WIFI_PASSWORD  "YOUR_PASSWORD"
#define SERVER_HOST    "192.168.1.50"   // your PC's IP on the network
#define SERVER_PORT    5000
```

### 2. `Feedback/` — the buzzer
Three sounds, so the user knows what happened **without looking**:
- a short **tick** on every key press,
- a rising **two-tone chime** on a recognized fingerprint,
- a long **double buzz** on an error.

### 3. `Keypad/` — reading the buttons (with debouncing)
A mechanical button doesn't switch cleanly — it "bounces", making/breaking contact for a few milliseconds. Without handling this, one press could register as ten. The keypad module uses **software debouncing**: it only accepts a press once the signal has been stable for ~40 ms, and it reports each press **exactly once** (on the moment it goes down).

### 4. `Display/` — the OLED screen
A thin wrapper over the Adafruit graphics libraries. It offers two simple screens: a generic *title + body* screen, and an *idle* screen showing Wi-Fi status and the device's IP. If the screen isn't connected, every draw call quietly does nothing, so the device still works "headless."

### 5. `Biometric/` — the fingerprint sensor
Wraps the AS608. Two key operations:
- **`matchOnce()`** — take one picture, ask the sensor "do you recognize this?", and return the matched ID (or "no finger" / "not recognized" / "error").
- **`enroll()`** — guide the user to scan the same finger **twice**, build a template, and store it in the sensor's flash. New users get the next free ID automatically.

### 6. `Network/` — Wi-Fi and the "data pump"
Connects to Wi-Fi, automatically reconnects if the link drops, and provides **`sendPunch()`** which builds the JSON message and POSTs it to the PC. It fails fast when offline so the UI can say "couldn't send" instead of freezing.

### 7. `App/` — the state machine (the conductor)
This is where it all comes together. The UI is a **non-blocking state machine** — it never gets "stuck" waiting, so Wi-Fi and the sensor keep working in the background. The states:

```
        ┌──────┐  OK   ┌──────┐  OK (Clock In/Out)  ┌───────┐
        │ IDLE │ ────► │ MENU │ ──────────────────► │ CLOCK │
        └──────┘       └──────┘                     └───────┘
            ▲             │  OK (Enroll)                 │ match
            │             ▼                              ▼
            │          ┌────────┐                   ┌────────┐
            └───────── │ ENROLL │ ────────────────► │ RESULT │
              (timeout)└────────┘     (timeout)     └────────┘
```

- **IDLE** — standby; shows connection status. Press **OK** to open the menu.
- **MENU** — choose *Clock In*, *Clock Out*, or *Enroll User* with Up/Down.
- **CLOCK** — wait for a finger; on a match, beep + send the punch.
- **ENROLL** — admin flow to register a new finger.
- **RESULT** — show the outcome briefly, then return to IDLE.

### `main.ino` — the thin top layer
Just `setup()` (initialize every module) and `loop()` (call `App::tick()` over and over). All the real logic lives in the modules — `main.ino` is only the wiring.

---

## 🖥️ The backend & web dashboard

The backend is a single Python file, [`backend/server.py`](backend/server.py), using **Flask** (a tiny web framework). It does three jobs:

1. **Receives punches** from the device at `POST /punch`, timestamps them, and appends a row to **`attendance_log.csv`**.
2. **Keeps a user registry** in **`users.csv`** (mapping each `fingerprint_ID` to a human name). Unknown IDs are auto-added so they appear immediately, ready to be renamed.
3. **Serves a live web dashboard** at `/`.

### The dashboard

Open it in a browser (on the PC: **`http://localhost:5000/`** or **`http://127.0.0.1:5000/`**). It auto-refreshes every 3 seconds and shows:

- **Stat cards** — Currently In · Registered Users · Total Punches.
- **Present Now** — who is clocked in and since when.
- **Users panel** — add/rename/delete users right from the browser.
- **Recent Activity** — full history with green *Clock In* / red *Clock Out* tags.

<div align="center">

![Web dashboard](webApplication.png)

*The live web dashboard — stats, who's present, user management, and recent activity.*

</div>

### The data files (why CSV?)
CSV opens directly in **Excel/Google Sheets**, needs no database to get started, and maps 1:1 to a future **PostgreSQL** table. The schema is intentionally flat:

| `attendance_log.csv` column | Example |
|------------------------------|---------|
| `timestamp_iso` | `2026-06-16T23:38:15+03:30` |
| `timestamp_unix` | `1781640495` |
| `device_id` | `TERMINAL-01` |
| `fingerprint_ID` | `3` |
| `action` | `clock_in` |

### The HTTP API (also usable on its own)

| Method | Route | Purpose |
|--------|-------|---------|
| `GET` | `/` | the web dashboard |
| `POST` | `/punch` | receive a punch from the ESP8266 |
| `GET` | `/health` | liveness check |
| `GET` | `/api/summary` | counts + who is present |
| `GET` | `/api/punches?n=50` | recent punches (with names) |
| `GET` | `/api/users` | list users |
| `POST` | `/api/users` | add/update `{fingerprint_ID, name}` |
| `DELETE` | `/api/users/<id>` | remove a user |

---

## 🚀 Build & run — step by step

### Part A — The backend (PC)

```bash
cd backend
python -m venv .venv
source .venv/bin/activate          # Windows: .venv\Scripts\activate
pip install -r requirements.txt
python server.py
```

You should see:
```
[backend] dashboard : http://0.0.0.0:5000/
 * Running on http://127.0.0.1:5000
```
Open **`http://localhost:5000/`** in your browser. The dashboard appears (empty at first).

### Part B — The firmware (ESP8266)

1. **Install the ESP8266 core** — Arduino IDE → *Boards Manager* → search **esp8266** → install.
2. **Install libraries** (Library Manager):
   - Adafruit GFX
   - Adafruit SSD1306
   - **Adafruit BusIO** *(required by the two above — provides `Adafruit_I2CDevice.h`)*
   - Adafruit Fingerprint Sensor Library
   *(SoftwareSerial ships with the esp8266 core.)*
3. **Edit `src/Config/Config.h`** with your Wi-Fi name/password and your PC's IP (find it with `hostname -I` on Linux / `ipconfig` on Windows).
4. **Open `main.ino`**, select **NodeMCU 1.0**, pick the port, and **Upload**.
5. **Open Serial Monitor at 115200 baud** to watch it boot and connect.

> ✅ **Sanity check:** on boot the Serial Monitor prints a Wi-Fi scan and `[WiFi] connected, IP=192.168.x.x`. The OLED shows **WiFi: ONLINE**.

---

## 🎛️ Using the device

| Screen | What to do |
|--------|------------|
| **Idle** | Shows Wi-Fi status + IP. Press **OK** to open the menu. |
| **Menu** | **Up/Down** to move between *Clock In · Clock Out · Enroll User*; **OK** to select; **Back** to go back. |
| **Clock In/Out** | Place an enrolled finger → success chime → the punch is sent and appears on the dashboard. |
| **Enroll** | Scan the same finger twice; the next free ID is assigned and saved to the sensor. Then open the dashboard's **Users** panel to give that ID a name. |

---

## 🧪 Troubleshooting (lessons learned)

These are real issues encountered while building this in a day — documented so you don't lose hours on them.

- **ESP8266 won't join the Wi-Fi hotspot.** The ESP8266 is **2.4 GHz only** — it cannot see 5 GHz networks. On phones, force the hotspot to *2.4 GHz* (Android: "AP Band"; iPhone: "Maximize Compatibility").
- **Network name has an invisible character.** A hotspot named `KEYHAN ` (with a *trailing space*) won't match `"KEYHAN"` — the ESP joins by exact bytes. If in doubt, rename the network to something simple with no spaces. *(The firmware's boot-time Wi-Fi scan prints the exact SSID bytes to help spot this.)*
- **`curl` to the server returns nothing, but the device works.** A local **proxy/VPN** (e.g. an `http_proxy` env var) can hijack `curl`. The ESP8266 doesn't use it. Test with `curl --noproxy '*' http://<PC-IP>:5000/health`, or just open the dashboard in a browser.
- **Firewall blocks the punch.** Allow the port: `sudo ufw allow 5000/tcp`.
- **Punch never arrives over a phone hotspot.** Some hotspots enable *client isolation*, blocking device-to-device traffic. Use a normal router if possible.
- **Board won't boot after wiring buttons.** A button on a strapping pin (GPIO0/2/15) held at the wrong level during power-up halts boot. Keep buttons released at boot, or move them to safe pins.

---

## 📂 Project structure

```
attendance_device/main/
├─ main.ino                      # Orchestrator: setup() / loop() only
├─ device.jpg                    # Photo of the assembled device
├─ shematic.jpeg                 # Wiring schematic
├─ webApplication.png            # Screenshot of the web dashboard
├─ src/                          # Firmware modules (one folder each)
│  ├─ Config/    Config.h        # Pin map + Wi-Fi + server address
│  ├─ Feedback/  Feedback.*      # Buzzer tones
│  ├─ Keypad/    Keypad.*        # 1×4 keypad + software debounce
│  ├─ Display/   Display.*       # SSD1306 OLED helpers
│  ├─ Biometric/ Biometric.*     # AS608 match / enroll
│  ├─ Network/   Network.*       # Wi-Fi link + HTTP data pump
│  └─ App/       App.*           # UI state machine
└─ backend/
   ├─ server.py                  # Flask: /punch + JSON API + web dashboard
   ├─ requirements.txt
   ├─ attendance_log.csv         # punch history (auto-created)
   └─ users.csv                  # id -> name registry (auto-created)
```

---

## 🗺️ Roadmap

- [ ] CSV export button on the dashboard
- [ ] Per-user daily hours (clock-in → clock-out durations)
- [ ] PostgreSQL backend option alongside CSV
- [ ] NTP time sync on the device (offline timestamping)
- [ ] Buffer punches on the device while Wi-Fi is down, replay on reconnect
- [ ] Admin PIN to protect the Enroll menu

---

## 📄 License & author

Released under the **MIT License** — free to use, modify, and learn from.

**Author:** Salehi.K — hardware, firmware, backend, and dashboard.

> Designed and implemented in **a single day** ⚡ as an open-source learning project. If it helped you, a ⭐ on the repo is appreciated!
