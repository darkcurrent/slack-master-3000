/**
 * ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                         SLACKMASTER 3000                                   ║
 * ║                    "Work smarter, not harder" 🦥                          ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝
 * 
 * An ESP32-based BLE Mouse jiggler that keeps your computer awake.
 * 
 * MODES:
 * - Mode 1: 1px Jiggle (Subtle left-right movement)
 * - Mode 2: Brownian Motion (Random wandering)
 * 
 * CONTROL: Double-tap the touch pin (GPIO 4) to switch modes
 * 
 * REQUIRED LIBRARY:
 * ESP32-BLE-Mouse by T-vK: https://github.com/T-vK/ESP32-BLE-Mouse
 * 
 * NOTE: Use ESP32 Board Package version 2.0.17
 */

#include <BleMouse.h>
#include <esp_mac.h>

// ═══════════════════════════════════════════════════════════════════════════
// DEVICE CONFIGURATION
// ═══════════════════════════════════════════════════════════════════════════
#define DEVICE_NAME "MX Master 3S"           // Bluetooth device name
#define DEVICE_MANUFACTURER "Logitech"       // Manufacturer string
#define BATTERY_INITIAL 100                  // Starting battery level (%)
#define BATTERY_DROP_INTERVAL 3600000        // Battery drops 1% per hour (ms)

// Logitech MAC Address OUI
// Uses C0:77:43 (Logitech) + Random ending
uint8_t newMACAddress[] = {0xC0, 0x77, 0x43, 0xE2, 0x19, 0x84}; // Ends in 1984 ;)

// ═══════════════════════════════════════════════════════════════════════════
// TOUCH CONFIGURATION
// ═══════════════════════════════════════════════════════════════════════════
#define TOUCH_PIN T0                         // GPIO 4 - Touch sensor pin
#define TOUCH_THRESHOLD 80                   // Sensitivity (higher = more sensitive)
#define DOUBLE_TAP_TIME 500                  // Max time for double-tap (ms)

// ═══════════════════════════════════════════════════════════════════════════
// MOUSE CONFIGURATION
// ═══════════════════════════════════════════════════════════════════════════
#define JIGGLE_INTERVAL 1000                 // Mode 1: Interval (ms)
#define BROWNIAN_INTERVAL 33                 // Mode 2: Movement speed (lower = faster)

// ═══════════════════════════════════════════════════════════════════════════
// BLE OBJECT
// ═══════════════════════════════════════════════════════════════════════════
BleMouse bleMouse(DEVICE_NAME, DEVICE_MANUFACTURER, BATTERY_INITIAL);

// ═══════════════════════════════════════════════════════════════════════════
// GLOBAL VARIABLES
// ═══════════════════════════════════════════════════════════════════════════
int currentMode = 1;  // 1 = Jiggle, 2 = Brownian

// Timers
unsigned long lastMouseAction = 0;
unsigned long lastBatteryUpdate = 0;

// Battery simulation
uint8_t batteryLevel = BATTERY_INITIAL;

// Touch detection
unsigned long lastTouchTime = 0;
int touchCount = 0;
bool wasTouched = false;

void setup() {
  Serial.begin(115200);
  
  // Change MAC Address
  esp_base_mac_addr_set(newMACAddress);
  
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("            SLACKMASTER 3000 ");
  Serial.println("╚════════════════════════════════════════╝");
  
  Serial.print("Spoofed MAC: ");
  for(int i=0; i<6; i++){
    Serial.printf("%02X", newMACAddress[i]);
    if(i<5) Serial.print(":");
  }
  Serial.println(" (Logitech OUI)");
  
  // Initialize BLE Mouse
  bleMouse.begin();
  
  Serial.println("BLE Mouse initialized.");
  Serial.print("Device: "); Serial.println(DEVICE_NAME);
  Serial.println("Double-tap GPIO 4 to switch modes.\n");
  
  randomSeed(esp_random());
}

void loop() {
  unsigned long now = millis();
  
  // 1. Check Touch
  checkTouch(now);
  
  // 2. Battery Simulation
  if (now - lastBatteryUpdate >= BATTERY_DROP_INTERVAL) {
    lastBatteryUpdate = now;
    if (batteryLevel > 1) {
      batteryLevel--;
      bleMouse.setBatteryLevel(batteryLevel);
      Serial.printf("[BATTERY] %d%%\n", batteryLevel);
    }
  }
  
  // 3. BLE Check
  if (!bleMouse.isConnected()) {
    static unsigned long lastPrint = 0;
    if (now - lastPrint > 3000) {
      Serial.println("[WAITING] Connection pending...");
      lastPrint = now;
    }
    delay(100);
    return;
  }
  
  // 4. Mouse Logic
  if (currentMode == 1) {
    // MODE 1: 1px Jiggle
    if (now - lastMouseAction >= JIGGLE_INTERVAL) {
      bleMouse.move(1, 0);
      delay(10);
      bleMouse.move(-1, 0);
      lastMouseAction = now;
      Serial.println("[MODE 1] Jiggle");
    }
  } 
  else {
    // MODE 2: Brownian Motion
    if (now - lastMouseAction >= BROWNIAN_INTERVAL) {
      int x = random(-5, 6); // -5 to +5
      int y = random(-5, 6);
      bleMouse.move(x, y);
      lastMouseAction = now;
      // Serial.printf("[MODE 2] Move (%d, %d)\n", x, y); // Commented to reduce spam
    }
  }
  
  delay(10);
}

void checkTouch(unsigned long now) {
  int touchValue = touchRead(TOUCH_PIN);
  bool isTouched = touchValue < TOUCH_THRESHOLD;
  
  if (isTouched && !wasTouched) {
    if (now - lastTouchTime > DOUBLE_TAP_TIME) touchCount = 0;
    
    touchCount++;
    lastTouchTime = now;
    Serial.printf("[TOUCH] %d/2 (Val: %d)\n", touchCount, touchValue);
    
    if (touchCount >= 2) {
      currentMode = (currentMode == 1) ? 2 : 1;
      Serial.printf("\n>>> MODE CHANGED TO: %d <<<\n\n", currentMode);
      touchCount = 0;
    }
  }
  wasTouched = isTouched;
}
