# 🦥 SlackMaster 3000

> *"Work smarter, not harder"*

An ESP32-based BLE Mouse jiggler that keeps your computer awake and your status **gloriously green** while you're... attending to important matters elsewhere. ☕🏖️

<p align="center">
  <img src="assets/banner.png" alt="SlackMaster 3000" width="100%">
</p>

---

## ✨ Features

| Feature | Description |
|---------|-------------|
| 🖱️ **Invisible Mouse** | Mode 1: Subtle 1px jiggle (undetectable to the naked eye) |
| 🎲 **Brownian Motion** | Mode 2: Random wandering across the screen |
| 📱 **Touch Control** | Double-tap GPIO 4 to switch modes - no buttons needed! |
| 🔋 **Battery Simulation** | Realistic drain (1%/hour) for authenticity |
| 🎭 **Stealth Identity** | Appears as "MX Master 3S" by "Logitech" |
| 🕵️‍♂️ **Paranoid Mode** | **Spoofs MAC Address** to match a real Logitech device (OUI C0:77:43) |

---

## 🎮 Modes

| Mode | Behavior | Description |
|------|----------|-------------|
| **1** | **Pixel Jiggle** | Moves 1px right, then back left. Invisible to humans, but keeps Teams/Slack/Zoom awake. |
| **2** | **Brownian Motion** | Randomly wanders around the screen naturally. Good for confusing cats. |

### 🔄 Switch Modes

**Double-tap GPIO 4 (T0)** to toggle between modes.
> 💡 **Tip:** No need for buttons! Just touching the bare GPIO 4 pin with your finger works perfectly due to high sensitivity settings.

---

## 📦 Requirements

- ESP32 Development Board
- ESP32 Board Package **2.0.17** (v3.x is incompatible!)
- [ESP32-BLE-Mouse](https://github.com/T-vK/ESP32-BLE-Mouse/archive/master.zip)

---

## 🚀 Quick Start

1. **Install Library:**
   Sketch → Include Library → Add .ZIP Library → Select `ESP32-BLE-Mouse.zip`

2. **Config:**
   - Board: **Select your ESP32 Board** (e.g., ESP32 Dev Module, DOIT ESP32, etc.)

3. **Compile & Upload:**
   - Upload `slack_master_3000.ino`

4. **Pair:**
   - Connect to **"MX Master 3S"** via Bluetooth
   - Enjoy your newfound freedom 🏝️

---

## ⚙️ Configuration

Edit `slack_master_3000.ino` to customize:

```cpp
// 🚀 Speed Settings
#define JIGGLE_INTERVAL 1000        // Mode 1: How often to twitch (ms)
#define BROWNIAN_INTERVAL 33        // Mode 2: Movement speed (lower = faster)
```

---

## ⚠️ Disclaimer

This project is for **educational and entertainment purposes only**.

Please use responsibly and in accordance with your employer's policies. We are not responsible for any consequences resulting from the use of this device, including but not limited to:

- Getting caught by your supervisor 👀
- Developing an unhealthy addiction to hammocks 🏝️
- Becoming too relaxed 😴
- Your cat attacking the screen because of Mode 2 🐈
- IT Dept scratching their heads why a "Logitech" mouse consumes so much coffee ☕

---

## 📜 License

MIT License - Do whatever you want with it, just don't blame us! 🤷

---

<p align="center">
  <sub>Made with 💤 by someone who values work-life balance</sub>
</p>
