# 🦥 SlackMaster 3000

> *"Work smarter, not harder"*

An ESP32-based BLE Mouse jiggler that keeps your computer awake and your status **gloriously green** while you're... attending to important matters elsewhere. ☕🏖️

<p align="center">
  <img src="assets/banner.jpg" alt="SlackMaster 3000" width="100%">
</p>

---

## ✨ Features

| Feature | Description |
|---------|-------------|
| 🖱️ **Invisible Mouse** | Mode 1: Subtle jiggle (3px default, configurable for stubborn apps like Teams) |
| 🎲 **Brownian Motion** | Mode 2: Oval dance + noise + Show Desktop clicks with auto-center |
| ⏰ **Shift Modes** | 3 work/break patterns: 🚀 Hustle Hard, ⚖️ Balanced, or 🥐 Cool European Engineer |
| 📱 **Dual Touch Control** | GPIO 4 for movement modes, GPIO 12 for shift modes - no buttons! |
| 🎨 **Visual Feedback** | Mouse draws circle+line patterns (1-3 times) when switching modes |
| 🔋 **Battery Simulation** | Persistent, realistic drain with "Logitech-style" curve. Dies & auto-replaces! |
| 🎭 **Digital Twin** | Appears as a **real Logitech Pebble M350** - Same firmware, serial number, even scroll behavior! [How?](docs/digital_twin_spec.md) |
| 🕵️‍♂️ **Paranoid Mode** | Spoofs MAC, VID/PID, and BLE fingerprint. IT will need a ouija board to detect this. 👻 |

---

## 🎮 Movement Modes

| Mode | Behavior | Description |
|------|----------|-------------|
| **1** | **Pixel Jiggle** | Invisible micro-movements. No scroll, no clicks - safe to use while you're at the desk! 👀 |
| **2** | **Brownian Motion** | Full AFK mode: oval dance + random scrolls + Show Desktop clicks. For when you're truly gone. 🏖️ |

> 🎯 **Pro Tip:** Mode 1 won't disturb you if you're reading or in a meeting. Mode 2 is for when you're getting coffee. ☕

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

### Touch Controls

No buttons required! Control modes by simply touching the GPIO pins on your ESP32 board with your finger.

| Control | 1st Tap | 2nd Tap | 3rd Tap |
|---------|---------|---------|---------|
| **GPIO 4 (T0)** | 🎯 Pixel Jiggle | 🌀 Brownian Motion | - |
| **GPIO 12 (T5)** | 🚀 Continuous | ⚖️ Balanced | 🥐 Relaxed |

> 💡 **Visual Feedback:** After each mode switch, the mouse draws circle+line patterns (○—) in the top-left corner. Count the patterns to know which mode you're in!
>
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

1. **Install Library:** Sketch → Include Library → Add .ZIP Library → Select `ESP32-BLE-Mouse.zip`

2. **Config:** Board: **Select your ESP32 Board** (e.g., ESP32 Dev Module, DOIT ESP32, etc.)

3. **Compile & Upload:** Upload `firmware/firmware.ino`

4. **Pair:** Connect to **"Logitech Pebble"** via Bluetooth.

5. Enjoy your newfound freedom 🏝️

---

## ⚙️ Configuration

Edit `firmware/firmware.ino` to customize:

```cpp
// ⚠️ DEBUGGING
#define TEST_MODE false                   // Set true for quick testing (minutes -> seconds)

// 🎮 CONTROLS (Capacitive Touch)
#define MOVEMENT_TOUCH_PIN T0             // GPIO 4
#define SHIFT_TOUCH_PIN T5                // GPIO 12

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

// ⏰ Shift Timings (Search for "SHIFT MODE TIMING")
#define BALANCED_WORK_MIN ...             // Adjust work duration (default: 40m)
#define BALANCED_BREAK_MIN ...            // Adjust break duration (default: 5m)
// ... customize Relaxed and Continuous modes in the code!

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

### ⚖️ Legal Notice

This project is provided for **educational and research purposes only**.

- This is **NOT** an official Logitech product and is not endorsed by Logitech
- We are not affiliated with Logitech International S.A. in any way
- "Logitech" and "Pebble" are registered trademarks of Logitech International S.A.
- Device fingerprinting is implemented for interoperability research and BLE protocol learning
- **Do not** use this project to misrepresent hardware identity for fraudulent purposes
- **Do not** sell devices using this code as "genuine" branded products
- The authors assume no liability for misuse of this software

---

## 📜 License

MIT License - See [LICENSE](LICENSE) for details.

---

<p align="center">
  <sub>Made with 💤 by someone who values work-life balance</sub>
</p>
