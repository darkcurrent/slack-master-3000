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
| 🖱️ **Invisible Mouse** | Mode 1: Subtle jiggle (3px default, configurable for stubborn apps like Teams) |
| 🎲 **Brownian Motion** | Mode 2: Oval dance + noise + Show Desktop clicks with auto-center |
| ⏰ **Shift Modes** | 3 work/break patterns: Hustle Hard, Balanced, or European Engineer 🇪🇺 |
| 📱 **Dual Touch Control** | GPIO 4 for movement modes, GPIO 12 for shift modes - no buttons! |
| 🎨 **Visual Feedback** | Mouse draws circle+line patterns (1-3 times) when switching modes |
| 🔋 **Battery Simulation** | Persistent, realistic drain with "Logitech-style" curve. Dies & auto-replaces! |
| 🎭 **Stealth Identity** | Appears as "MX Master 3S" by "Logitech" |
| 🕵️‍♂️ **Paranoid Mode** | **Spoofs MAC Address** to match a real Logitech device (OUI C0:77:43) |

---

## 🎮 Movement Modes

| Mode | Behavior | Description |
|------|----------|-------------|
| **1** | **Pixel Jiggle** | Moves configurable pixels right, then back left. Invisible to humans, keeps Teams/Slack/Zoom awake. |
| **2** | **Brownian Motion** | Variable oval + smoothed noise. Clicks Show Desktop every 30-90s, then returns to center. Cats hate it! 🐈 |

> 🎯 **Pro Tip:** Mode 1 fools simple apps. Mode 2 is for stubborn ones like Teams. If Mode 1 keeps you green, stick with it! 💚

---

## ⏰ Shift Modes (Work/Break Patterns)

| Mode | Work Duration | Break Duration | Description |
|------|---------------|----------------|-------------|
| **1** | ∞ | None | **Continuous** - For the grindset 💪 Never stops, never slows down |
| **2** | 40-55 min | 5-10 min | **Balanced** - Ideal worker pattern. Default mode for sustainable productivity |
| **3** | 25-40 min | 12-20 min | **Relaxed** - European engineer lifestyle ☕ Coffee breaks > burnout |

> 😴 **During breaks:** Mouse movement pauses automatically. Resume work when break ends!

---

## 🔄 Mode Switching & Visual Feedback

### Movement Modes (GPIO 4)

**Double-tap GPIO 4 (T0)** to toggle between Pixel Jiggle ↔ Brownian Motion.

- **Feedback:** Mouse draws 1-2 circle+line patterns (○—) in top-left corner

### Shift Modes (GPIO 12)

**Double-tap GPIO 12 (T5)** to cycle: Continuous → Balanced → Relaxed → (repeat)

- **Feedback:** Mouse draws 1-3 circle+line patterns (○—) in top-left corner

> 💡 **Tip:** No need for buttons! Just touch the bare GPIO pin with your finger. High sensitivity settings make it work perfectly.
>
> ⚡ **Safety:** Before touching pins, touch the ESP32's metal shield first to discharge static electricity and protect the chip!

---

## 🔋 Battery Simulation (The Real MVP)

No fake 100% forever here! SlackMaster 3000 features a **hyper-realistic battery simulation** that would make Logitech engineers proud (or confused).

### Features

| Feature | Description |
|---------|-------------|
| 💾 **Persistent Storage** | Battery level survives reboots. Unplug it, plug it back - still at 73%! |
| 📉 **Non-Linear Curve** | Shows 100% for ages, then suddenly "Wait, 5%?!" Just like real life. |
| 🎲 **Random Drain** | Drops 1% every 45-90 mins randomly. Because your "usage" varies, right? 😉 |
| 💀 **Death & Rebirth** | At 0%, device disconnects. After a "human" delay (30s-2min), magically returns at 100%. |

<p align="center">
  <img src="assets/battery_curve.png" alt="Battery Discharge Curve" width="80%">
</p>

---

## 📦 Requirements

- ESP32 Development Board
- ESP32 Board Package **2.0.17** (v3.x is incompatible!)
- [ESP32-BLE-Mouse](https://github.com/T-vK/ESP32-BLE-Mouse/archive/master.zip)

---

## 🚀 Quick Start

1. **Install Library:**
   - Sketch → Include Library → Add .ZIP Library → Select `ESP32-BLE-Mouse.zip`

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
// 🚀 Mode 1: Subtle Jiggle
#define JIGGLE_INTERVAL 1000              // How often to twitch (ms)
#define JIGGLE_AMPLITUDE 3                // Pixels to move (increase if Teams is stubborn)

// 🌀 Mode 2: Complex Motion
#define BROWNIAN_INTERVAL 15              // Movement speed (lower = faster)
#define BROWNIAN_AMPLITUDE 35             // Brownian noise range

// 🖥️ Show Desktop (Mode 2 only)
#define SHOW_DESKTOP_MIN_INTERVAL 30000   // Min time between clicks (30 sec)
#define SHOW_DESKTOP_MAX_INTERVAL 90000   // Max time between clicks (90 sec)

// 📺 Display Settings (adjust for your setup)
#define RESOLUTION_PRESET 0               // 0=1080p, 1=1440p, 2=4K
#define SCALING_PRESET 0                  // 0=100%, 1=125%, 2=150%, 3=175%, 4=200%

// 🔵 Variable Oval Motion (Mode 2 - the main dance)
#define OVAL_A_BASE 80                    // Horizontal groove
#define OVAL_B_BASE 50                    // Vertical groove
#define OVAL_VARIATION 30                 // How funky the dance gets

// 🎯 Smoothing (makes movements silky smooth)
#define SMOOTHING_FACTOR 0.3              // 0.0-1.0 (lower = smoother)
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

### ⚡ Electrical Safety

- **Power Source:** Only use reliable USB power sources. Unreliable power supplies may pose electric shock risks.
- **Static Discharge:** Before touching GPIO pins, touch the ESP32's metal shield to ground yourself and discharge static electricity. This protects the sensitive electronics from ESD damage.

---

## 📜 License

MIT License - Do whatever you want with it, just don't blame us! 🤷

---

<p align="center">
  <sub>Made with 💤 by someone who values work-life balance</sub>
</p>
