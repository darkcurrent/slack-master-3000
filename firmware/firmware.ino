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
#define JIGGLE_AMPLITUDE 3                   // Mode 1: Pixels to move (increase if Teams doesn't detect)
#define BROWNIAN_INTERVAL 15                 // Mode 2: Movement speed in ms (lower = faster)
#define BROWNIAN_AMPLITUDE 35                // Mode 2: Movement range in pixels (increased!)

// ═══════════════════════════════════════════════════════════════════════════
// SHOW DESKTOP CONFIGURATION (Mode 2 only)
// ═══════════════════════════════════════════════════════════════════════════
#define SHOW_DESKTOP_MIN_INTERVAL 30000      // Min time between clicks (30 sec)
#define SHOW_DESKTOP_MAX_INTERVAL 90000      // Max time between clicks (90 sec)
#define CORNER_MOVE_AMOUNT 5000              // Pixels to move to corner (each axis)

// Screen resolution preset (select one)
// 0 = 1920x1080 (Full HD)
// 1 = 2560x1440 (QHD)
// 2 = 3840x2160 (4K)
#define RESOLUTION_PRESET 0

#if RESOLUTION_PRESET == 0
  #define SCREEN_WIDTH 1920
  #define SCREEN_HEIGHT 1080
#elif RESOLUTION_PRESET == 1
  #define SCREEN_WIDTH 2560
  #define SCREEN_HEIGHT 1440
#elif RESOLUTION_PRESET == 2
  #define SCREEN_WIDTH 3840
  #define SCREEN_HEIGHT 2160
#endif

// Windows Display Scaling (affects mouse movement interpretation)
// 0 = 100% (default)
// 1 = 125%
// 2 = 150%
// 3 = 175%
// 4 = 200%
#define SCALING_PRESET 0

#if SCALING_PRESET == 0
  #define SCALING_FACTOR 1.0
#elif SCALING_PRESET == 1
  #define SCALING_FACTOR 1.25
#elif SCALING_PRESET == 2
  #define SCALING_FACTOR 1.5
#elif SCALING_PRESET == 3
  #define SCALING_FACTOR 1.75
#elif SCALING_PRESET == 4
  #define SCALING_FACTOR 2.0
#endif

// ═══════════════════════════════════════════════════════════════════════════
// OVAL MOTION CONFIGURATION (Mode 2 - variable ellipse)
// ═══════════════════════════════════════════════════════════════════════════
#define OVAL_ENABLED true                    // Enable oval motion overlay
#define OVAL_A_BASE 80                       // Base semi-axis A (horizontal)
#define OVAL_B_BASE 50                       // Base semi-axis B (vertical)
#define OVAL_VARIATION 30                    // How much A and B vary over time
#define OVAL_SPEED 0.08                      // Main rotation speed (radians/step)
#define OVAL_MORPH_SPEED 0.005               // How fast oval shape changes

// ═══════════════════════════════════════════════════════════════════════════
// SMOOTHING CONFIGURATION (for Brownian motion only)
// ═══════════════════════════════════════════════════════════════════════════
#define SMOOTHING_FACTOR 0.3                 // 0.0-1.0 (lower = smoother, higher = more responsive)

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

// Show Desktop (Mode 2)
unsigned long lastShowDesktop = 0;
unsigned long nextShowDesktopInterval = 0;

// Oval motion state (Mode 2)
float ovalAngle = 0;           // Current position on oval
float ovalMorphAngle = 0;      // Controls oval shape change

// Smoothing state (exponential moving average)
float smoothedX = 0;
float smoothedY = 0;

// ═══════════════════════════════════════════════════════════════════════════
// HELPER FUNCTIONS
// ═══════════════════════════════════════════════════════════════════════════

// Move in one direction only (BLE HID max = 127 per report)
void moveDirection(int totalX, int totalY) {
  int remainingX = abs(totalX);
  int remainingY = abs(totalY);
  int signX = (totalX >= 0) ? 1 : -1;
  int signY = (totalY >= 0) ? 1 : -1;
  
  while (remainingX > 0 || remainingY > 0) {
    int stepX = min(remainingX, 127) * signX;
    int stepY = min(remainingY, 127) * signY;
    bleMouse.move(stepX, stepY);
    remainingX -= abs(stepX);
    remainingY -= abs(stepY);
    delay(3);
  }
}

// Move to bottom-right corner: Multiple passes to ensure reaching absolute corner
// This handles display scaling issues (125%, 150%, etc.)
void moveToCorner() {
  // Pass 1: Large movement to get close to corner
  Serial.println("  -> Pass 1: Moving RIGHT (10000px)...");
  moveDirection(10000, 0);
  delay(30);
  
  Serial.println("  -> Pass 1: Moving DOWN (10000px)...");
  moveDirection(0, 10000);
  delay(30);
  
  // Pass 2: Extra nudges to guarantee hitting absolute edge
  Serial.println("  -> Pass 2: Extra nudge RIGHT...");
  moveDirection(2000, 0);
  delay(20);
  
  Serial.println("  -> Pass 2: Extra nudge DOWN...");
  moveDirection(0, 2000);
  delay(100);  // Wait for OS to process all movements
  
  Serial.println("  -> Corner reached!");
}

// Move to screen center using top-left corner as guaranteed reference point
// Goes to (0,0) first with large negative movements, then moves to center
void moveToCenter() {
  // Step 1: Go to top-left corner (0, 0) - guaranteed with negative overshoot
  Serial.println("  -> Going to top-left (0,0) first...");
  moveDirection(-10000, -10000);
  delay(50);
  
  // Step 2: Move to center from (0, 0) with positive values
  int centerX = (int)((SCREEN_WIDTH / 2) * SCALING_FACTOR);
  int centerY = (int)((SCREEN_HEIGHT / 2) * SCALING_FACTOR);
  Serial.printf("  -> Moving to center (+%d, +%d) [scale %.0f%%]...\n", centerX, centerY, SCALING_FACTOR * 100);
  moveDirection(centerX, centerY);
}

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
    // MODE 1: Subtle Jiggle (configurable amplitude)
    if (now - lastMouseAction >= JIGGLE_INTERVAL) {
      bleMouse.move(JIGGLE_AMPLITUDE, 0);
      delay(10);
      bleMouse.move(-JIGGLE_AMPLITUDE, 0);
      lastMouseAction = now;
      Serial.printf("[MODE 1] Jiggle (%dpx)\n", JIGGLE_AMPLITUDE);
    }
  } 
  else {
    // MODE 2: Brownian Motion + Circular Overlay + Show Desktop
    
    // Check if it's time for Show Desktop click
    if (nextShowDesktopInterval == 0) {
      // Initialize first interval
      nextShowDesktopInterval = random(SHOW_DESKTOP_MIN_INTERVAL, SHOW_DESKTOP_MAX_INTERVAL + 1);
      lastShowDesktop = now;
    }
    
    if (now - lastShowDesktop >= nextShowDesktopInterval) {
      // Step 1: Move to bottom-right corner (sequential: right then down)
      Serial.println("[MODE 2] Moving to bottom-right corner...");
      moveToCorner();
      delay(200);
      
      // Step 2: First click (Show Desktop - minimize windows)
      bleMouse.click(MOUSE_LEFT);
      Serial.println("[MODE 2] Show Desktop clicked! (minimizing)");
      
      // Step 3: Wait 2 seconds
      delay(2000);
      
      // Step 4: Second click (restore windows)
      bleMouse.click(MOUSE_LEFT);
      Serial.println("[MODE 2] Show Desktop clicked! (restoring)");
      delay(300);
      
      // Step 5: Move to screen center
      moveToCenter();
      delay(200);
      Serial.println("[MODE 2] Moved to center.");
      
      // Set next random interval
      nextShowDesktopInterval = random(SHOW_DESKTOP_MIN_INTERVAL, SHOW_DESKTOP_MAX_INTERVAL + 1);
      lastShowDesktop = millis();
      Serial.printf("[MODE 2] Next Show Desktop in %lu seconds\n", nextShowDesktopInterval / 1000);
    }
    
    // Complex motion: Variable Oval + Smoothed Brownian noise
    if (now - lastMouseAction >= BROWNIAN_INTERVAL) {
      // Oval overlay (ellipse with slowly changing a/b axes)
      float ovalX = 0;
      float ovalY = 0;
      if (OVAL_ENABLED) {
        // Calculate current semi-axes (they vary over time)
        float currentA = OVAL_A_BASE + OVAL_VARIATION * sin(ovalMorphAngle);
        float currentB = OVAL_B_BASE + OVAL_VARIATION * cos(ovalMorphAngle * 0.7);  // Different rate
        
        // Calculate position on oval
        ovalX = currentA * cos(ovalAngle);
        ovalY = currentB * sin(ovalAngle);
        
        // Update angles
        ovalAngle += OVAL_SPEED;
        ovalMorphAngle += OVAL_MORPH_SPEED;
        if (ovalAngle > 2 * PI) ovalAngle -= 2 * PI;
        if (ovalMorphAngle > 2 * PI) ovalMorphAngle -= 2 * PI;
      }
      
      // Base Brownian motion (random noise) - smaller amplitude as noise on top of oval
      float rawBrownianX = random(-BROWNIAN_AMPLITUDE, BROWNIAN_AMPLITUDE + 1);
      float rawBrownianY = random(-BROWNIAN_AMPLITUDE, BROWNIAN_AMPLITUDE + 1);
      
      // Apply exponential smoothing to Brownian only (NOT to oval or Show Desktop moves)
      smoothedX = SMOOTHING_FACTOR * rawBrownianX + (1 - SMOOTHING_FACTOR) * smoothedX;
      smoothedY = SMOOTHING_FACTOR * rawBrownianY + (1 - SMOOTHING_FACTOR) * smoothedY;
      
      // Combined movement: Oval (main pattern) + Smoothed Brownian (subtle noise)
      int totalX = (int)(ovalX + smoothedX);
      int totalY = (int)(ovalY + smoothedY);
      bleMouse.move(totalX, totalY);
      lastMouseAction = now;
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
