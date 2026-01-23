# 🎭 The Art of Digital Deception

> *"Any sufficiently advanced mouse jiggler is indistinguishable from a real mouse."*  
> — Arthur C. Clarke (probably)

## What's This About?

Ever wondered what it takes to make a $5 ESP32 board **completely indistinguishable** from a $30 Logitech Pebble M350? Welcome to the rabbit hole of BLE fingerprinting, where we reverse-engineered a real mouse and cloned its digital soul.

## The Anatomy of a Perfect Disguise

When you connect a Bluetooth device, your OS doesn't just see a name. It reads a **fingerprint** — a collection of characteristics that uniquely identify the device. Here's what we're spoofing:

| What IT Sees | Our Value | Why It Matters |
|--------------|-----------|----------------|
| **Device Name** | `Logitech Pebble` | First impression. Boring but essential. |
| **Manufacturer** | `Logitech` | "Ah yes, a legitimate peripheral." |
| **Model Number** | `Logitech Pebble` | Double confirmation. We're committed to the bit. |
| **Serial Number** | `89E2A17771642B43` | Unique ID. Ours is a "sibling" of a real device. |
| **Firmware Version** | `MPM18.00_0007` | Extracted from a real Pebble. Down to the underscore. |
| **Software Version** | `00590900B0` | Cryptic hex string? Don't ask questions. |
| **Hardware Version** | `1.0` | Classic. Timeless. Trustworthy. |
| **VID/PID** | `046D:B021` | USB Vendor/Product IDs. Logitech's official codes. |
| **Appearance** | `03C2` (Mouse) | BLE says "I'm a mouse." Not a keyboard. Not a toaster. |

## How Deep Does This Go?

### Level 1: Script Kiddie

- Change the device name to "Logitech Mouse"
- **Detection:** 5 seconds by anyone who opens Device Manager

### Level 2: Enthusiast

- Spoof MAC address with Logitech OUI
- Set manufacturer string
- **Detection:** IT might notice firmware version is missing

### Level 3: Paranoid Engineer (You Are Here)

- Clone **every single BLE characteristic** from a real device
- Match firmware versions, serial number format, even the PnP revision
- Implement realistic battery drain curves
- Add random scroll events to mimic human usage
- **Detection:** Requires a Bluetooth packet sniffer and a suspicious mind

## The Secret Sauce

The real magic happens in `BleMouse.cpp`, where we manually inject characteristics into the BLE Device Information Service (UUID `0x180A`). The standard library doesn't expose these, so we had to get... creative.

```cpp
// Excerpt from the digital twin injection
BLEService* pDisService = pServer->getServiceByUUID((uint16_t)0x180A);
pSerial->setValue("89E2A17771642B43");  // Not random. Not generic. Perfect.
pFirmware->setValue("MPM18.00_0007");   // Extracted from the real deal
```

## Why This Matters

Because if you're going to build a mouse jiggler, you might as well build the **Mona Lisa** of mouse jigglers.

This isn't just about fooling activity monitors. It's about:

- **Craftsmanship** — Doing it right, down to the last hex digit
- **Stealth** — Being invisible in plain sight
- **Education** — Understanding how BLE fingerprinting actually works
- **Fun** — Because why not? 🦥

## Disclaimer

This is a **research project** and **educational tool**. Use it responsibly. Don't blame us if:

- Your IT department develops trust issues
- You become too relaxed
- You start questioning what else in your life is a digital twin

---

*Made with ☕ and an unhealthy obsession with Bluetooth LE Explorer*
