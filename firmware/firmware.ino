/**
 * ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                         SLACKMASTER 3000                                   ║
 * ║                    "Work smarter, not harder" 🦥                          ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝
 * 
 * An ESP32-based BLE Mouse jiggler that keeps your computer awake.
 * 
 * MOVEMENT MODES (Double-tap GPIO 4):
 * - Mode 1: Pixel Jiggle (Subtle left-right movement) [DEFAULT]
 * - Mode 2: Brownian Motion (Random wandering)
 * 
 * SHIFT MODES (Double-tap GPIO 12):
 * - Mode 1: Continuous (Always active, no breaks)
 * - Mode 2: Balanced (40-55min work, 5-10min break) [DEFAULT]
 * - Mode 3: Relaxed (25-40min work, 12-20min break) 🇪🇺
 * 
 * REQUIRED LIBRARY:
 * ESP32-BLE-Mouse by T-vK: https://github.com/T-vK/ESP32-BLE-Mouse
 * 
 * NOTE: Use ESP32 Board Package version 2.0.17
 */

#include "BleMouse.h"
#include <esp_mac.h>
#include "feedback.h"
#include "battery_manager.h"

// ═══════════════════════════════════════════════════════════════════════════
// DEVICE CONFIGURATION
// ═══════════════════════════════════════════════════════════════════════════
#define DEVICE_NAME "Logitech Pebble"        // Bluetooth device name
#define DEVICE_MANUFACTURER "Logitech"       // Manufacturer string
#define FIRMWARE_VERSION "MPM18.00_0007"      // Firmware version string (matches real device)

// Logitech MAC Address OUI
// Uses C0:77:43 (Logitech) + Random ending
uint8_t newMACAddress[] = {0xC0, 0x77, 0x43, 0xE2, 0x19, 0x84}; // Ends in 1984 ;)

// ═══════════════════════════════════════════════════════════════════════════
// TOUCH CONFIGURATION
// ═══════════════════════════════════════════════════════════════════════════
#define MOVEMENT_TOUCH_PIN T0                // GPIO 4 - Movement mode switch
#define SHIFT_TOUCH_PIN T5                   // GPIO 12 - Shift mode switch
#define TOUCH_THRESHOLD 80                   // Sensitivity (higher = more sensitive)
#define DOUBLE_TAP_TIME 500                  // Max time for double-tap (ms)

// ═══════════════════════════════════════════════════════════════════════════
// MOUSE CONFIGURATION
// ═══════════════════════════════════════════════════════════════════════════
#define JIGGLE_INTERVAL 1000                 // Mode 1: Interval (ms)
#define JIGGLE_AMPLITUDE 3                   // Mode 1: Pixels to move
#define BROWNIAN_INTERVAL 15                 // Mode 2: Movement speed in ms
#define BROWNIAN_AMPLITUDE 35                // Mode 2: Movement range in pixels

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
// TEST MODE - Set to true for quick testing (short durations)
// ═══════════════════════════════════════════════════════════════════════════
#define TEST_MODE false  // ⚠️ SET TO false FOR PRODUCTION!

// ═══════════════════════════════════════════════════════════════════════════
// SHIFT MODE TIMING CONFIGURATION (in milliseconds)
// ═══════════════════════════════════════════════════════════════════════════
// Mode 1: Continuous - No breaks
#define CONTINUOUS_WORK_MIN 0
#define CONTINUOUS_WORK_MAX 0
#define CONTINUOUS_BREAK_MIN 0
#define CONTINUOUS_BREAK_MAX 0

#if TEST_MODE
  // TEST TIMINGS: Seconds instead of minutes
  // Mode 2: Balanced
  #define BALANCED_WORK_MIN (5UL * 1000UL)    // 5 seconds
  #define BALANCED_WORK_MAX (10UL * 1000UL)   // 10 seconds
  #define BALANCED_BREAK_MIN (3UL * 1000UL)   // 3 seconds
  #define BALANCED_BREAK_MAX (5UL * 1000UL)   // 5 seconds
  
  // Mode 3: Relaxed
  #define RELAXED_WORK_MIN (4UL * 1000UL)     // 4 seconds
  #define RELAXED_WORK_MAX (8UL * 1000UL)     // 8 seconds
  #define RELAXED_BREAK_MIN (5UL * 1000UL)    // 5 seconds
  #define RELAXED_BREAK_MAX (8UL * 1000UL)    // 8 seconds
#else
  // PRODUCTION TIMINGS: Minutes
  // Mode 2: Balanced - Ideal worker pattern
  #define BALANCED_WORK_MIN (40UL * 60UL * 1000UL)   // 40 minutes
  #define BALANCED_WORK_MAX (55UL * 60UL * 1000UL)   // 55 minutes
  #define BALANCED_BREAK_MIN (5UL * 60UL * 1000UL)   // 5 minutes
  #define BALANCED_BREAK_MAX (10UL * 60UL * 1000UL)  // 10 minutes
  
  // Mode 3: Relaxed - European engineer lifestyle 🇪🇺
  #define RELAXED_WORK_MIN (25UL * 60UL * 1000UL)    // 25 minutes
  #define RELAXED_WORK_MAX (40UL * 60UL * 1000UL)    // 40 minutes
  #define RELAXED_BREAK_MIN (12UL * 60UL * 1000UL)   // 12 minutes
  #define RELAXED_BREAK_MAX (20UL * 60UL * 1000UL)   // 20 minutes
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
#define SMOOTHING_FACTOR 0.3                 // 0.0-1.0 (lower = smoother)

// ═══════════════════════════════════════════════════════════════════════════
// BLE OBJECT & FEEDBACK
// ═══════════════════════════════════════════════════════════════════════════
BleMouse bleMouse(DEVICE_NAME, DEVICE_MANUFACTURER, 100); // Start with 100, manager will update
MouseFeedback feedback;
BatteryManager batteryManager;

// ═══════════════════════════════════════════════════════════════════════════
// GLOBAL VARIABLES
// ═══════════════════════════════════════════════════════════════════════════

// Movement Mode: 1 = Jiggle (default), 2 = Brownian
int currentMovementMode = 1;

// Shift Mode: 1 = Continuous, 2 = Balanced (default), 3 = Relaxed
int currentShiftMode = 2;

// Shift State
bool isTakingBreak = false;
unsigned long shiftStateStartTime = 0;
unsigned long currentStateDuration = 0;

// Timers
unsigned long lastMouseAction = 0;

// Movement mode touch detection (GPIO 4)
unsigned long lastMovementTouchTime = 0;
int movementTouchCount = 0;
bool wasMovementTouched = false;

// Shift mode touch detection (GPIO 12)
unsigned long lastShiftTouchTime = 0;
int shiftTouchCount = 0;
bool wasShiftTouched = false;

// Show Desktop (Mode 2)
unsigned long lastShowDesktop = 0;
unsigned long nextShowDesktopInterval = 0;

// Oval motion state (Mode 2)
float ovalAngle = 0;
float ovalMorphAngle = 0;

// Smoothing state (exponential moving average)
float smoothedX = 0;
float smoothedY = 0;

// Random Scroll Simulation
unsigned long lastScrollTime = 0;
unsigned long nextScrollInterval = 0;
#if TEST_MODE
  #define SCROLL_MIN_INTERVAL (5UL * 1000UL)   // 5 seconds in test mode
  #define SCROLL_MAX_INTERVAL (15UL * 1000UL)  // 15 seconds in test mode
#else
  #define SCROLL_MIN_INTERVAL (60UL * 1000UL)  // 1 minute
  #define SCROLL_MAX_INTERVAL (300UL * 1000UL) // 5 minutes
#endif

// Sleep state tracking (for logging)
bool wasOnBreak = false;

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

// Move to bottom-right corner
void moveToCorner() {
  Serial.println("  -> Pass 1: Moving RIGHT (10000px)...");
  moveDirection(10000, 0);
  delay(30);
  
  Serial.println("  -> Pass 1: Moving DOWN (10000px)...");
  moveDirection(0, 10000);
  delay(30);
  
  Serial.println("  -> Pass 2: Extra nudge RIGHT...");
  moveDirection(2000, 0);
  delay(20);
  
  Serial.println("  -> Pass 2: Extra nudge DOWN...");
  moveDirection(0, 2000);
  delay(100);
  
  Serial.println("  -> Corner reached!");
}

// Move to screen center
void moveToCenter() {
  Serial.println("  -> Going to top-left (0,0) first...");
  moveDirection(-10000, -10000);
  delay(50);
  
  int centerX = (int)((SCREEN_WIDTH / 2) * SCALING_FACTOR);
  int centerY = (int)((SCREEN_HEIGHT / 2) * SCALING_FACTOR);
  Serial.printf("  -> Moving to center (+%d, +%d) [scale %.0f%%]...\n", centerX, centerY, SCALING_FACTOR * 100);
  moveDirection(centerX, centerY);
}

// Get shift mode name for display
const char* getShiftModeName(int mode) {
  switch(mode) {
    case 1: return "Continuous";
    case 2: return "Balanced";
    case 3: return "Relaxed";
    default: return "Unknown";
  }
}

// Get movement mode name for display
const char* getMovementModeName(int mode) {
  switch(mode) {
    case 1: return "Pixel Jiggle";
    case 2: return "Brownian Motion";
    default: return "Unknown";
  }
}

// Calculate random duration for current shift mode
void calculateNextStateDuration() {
  if (currentShiftMode == 1) {
    // Continuous mode - no breaks
    currentStateDuration = 0;
    return;
  }
  
  unsigned long workMin, workMax, breakMin, breakMax;
  
  if (currentShiftMode == 2) {
    workMin = BALANCED_WORK_MIN;
    workMax = BALANCED_WORK_MAX;
    breakMin = BALANCED_BREAK_MIN;
    breakMax = BALANCED_BREAK_MAX;
  } else {
    workMin = RELAXED_WORK_MIN;
    workMax = RELAXED_WORK_MAX;
    breakMin = RELAXED_BREAK_MIN;
    breakMax = RELAXED_BREAK_MAX;
  }
  
  if (isTakingBreak) {
    currentStateDuration = random(breakMin, breakMax + 1);
  } else {
    currentStateDuration = random(workMin, workMax + 1);
  }
  
  shiftStateStartTime = millis();
  
  unsigned long durationMin = currentStateDuration / 60000;
  Serial.printf("[SHIFT] %s started (%lu min) - Mode: %s\n", 
    isTakingBreak ? "Break" : "Work",
    durationMin,
    getShiftModeName(currentShiftMode));
}

// ═══════════════════════════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════════════════════════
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
  
  // Initialize Battery Manager
  // Pass true for TEST_MODE to drain battery quickly
  batteryManager.begin(&bleMouse, TEST_MODE);
  
  // Initialize feedback module
  feedback.begin(&bleMouse, SCREEN_WIDTH, SCREEN_HEIGHT, SCALING_FACTOR);
  
  Serial.println("BLE Mouse initialized.");
  Serial.print("Device: "); Serial.println(DEVICE_NAME);
  Serial.print("Firmware: "); Serial.println(FIRMWARE_VERSION);
  Serial.println("\n--- CONTROLS ---");
  Serial.println("Double-tap GPIO 4:  Switch Movement Mode");
  Serial.println("Double-tap GPIO 12: Switch Shift Mode");
  Serial.printf("\n--- DEFAULTS ---\n");
  Serial.printf("Movement Mode: %s\n", getMovementModeName(currentMovementMode));
  Serial.printf("Shift Mode: %s\n\n", getShiftModeName(currentShiftMode));
  
  randomSeed(esp_random());
  
  // Initialize shift state (start working)
  isTakingBreak = false;
  calculateNextStateDuration();
}

// ═══════════════════════════════════════════════════════════════════════════
// MAIN LOOP
// ═══════════════════════════════════════════════════════════════════════════
void loop() {
  unsigned long now = millis();
  
  // 1. Check Touch Inputs
  checkMovementTouch(now);
  checkShiftTouch(now);
  
  // 2. Battery Manager Update
  batteryManager.update(now);
  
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
  
  // 4. Shift Mode State Machine
  updateShiftState(now);
  
  // 5. Mouse Logic (only if not on break)
  if (!isTakingBreak) {
    executeMouseMovement(now);
  }
  
  delay(10);
}

// ═══════════════════════════════════════════════════════════════════════════
// SHIFT STATE MACHINE
// ═══════════════════════════════════════════════════════════════════════════
void updateShiftState(unsigned long now) {
  // Continuous mode never takes breaks
  if (currentShiftMode == 1) {
    isTakingBreak = false;
    wasOnBreak = false;
    return;
  }
  
  // Check if current state duration has elapsed
  if (currentStateDuration > 0 && (now - shiftStateStartTime >= currentStateDuration)) {
    // Toggle state
    isTakingBreak = !isTakingBreak;
    calculateNextStateDuration();
  }
  
  // Sleep/Wake logging (only log on state change)
  if (isTakingBreak && !wasOnBreak) {
    Serial.println("[SLEEP] ☕ On break, entering sleep mode...");
    wasOnBreak = true;
  } else if (!isTakingBreak && wasOnBreak) {
    Serial.println("[WAKE] Break over, waking up...");
    delay(random(1000, 2000)); // Simulate wake delay
    wasOnBreak = false;
  }
}

// ═══════════════════════════════════════════════════════════════════════════
// MOUSE MOVEMENT EXECUTION
// ═══════════════════════════════════════════════════════════════════════════
void executeMouseMovement(unsigned long now) {
  if (currentMovementMode == 1) {
    // MODE 1: Subtle Jiggle (Non-intrusive - no scroll, user might be watching)
    if (now - lastMouseAction >= JIGGLE_INTERVAL) {
      bleMouse.move(JIGGLE_AMPLITUDE, 0);
      delay(10);
      bleMouse.move(-JIGGLE_AMPLITUDE, 0);
      lastMouseAction = now;
      Serial.printf("[MODE 1] Jiggle (%dpx)\n", JIGGLE_AMPLITUDE);
    }
  } 
  else {
    // MODE 2: Brownian Motion + Circular Overlay + Show Desktop + Random Scroll
    
    // Random Scroll Simulation (Mode 2 only - user is AFK)
    if (nextScrollInterval == 0) {
      nextScrollInterval = random(SCROLL_MIN_INTERVAL, SCROLL_MAX_INTERVAL + 1);
      lastScrollTime = now;
    }
    
    if (now - lastScrollTime >= nextScrollInterval) {
      int scrollAmount = random(-3, 4); // -3 to +3 lines
      if (scrollAmount != 0) {
        bleMouse.move(0, 0, scrollAmount);
        Serial.printf("[SCROLL] Random scroll: %d lines\n", scrollAmount);
      }
      nextScrollInterval = random(SCROLL_MIN_INTERVAL, SCROLL_MAX_INTERVAL + 1);
      lastScrollTime = now;
    }
    
    // Check if it's time for Show Desktop click
    if (nextShowDesktopInterval == 0) {
      nextShowDesktopInterval = random(SHOW_DESKTOP_MIN_INTERVAL, SHOW_DESKTOP_MAX_INTERVAL + 1);
      lastShowDesktop = now;
    }
    
    if (now - lastShowDesktop >= nextShowDesktopInterval) {
      Serial.println("[MODE 2] Moving to bottom-right corner...");
      moveToCorner();
      delay(200);
      
      bleMouse.click(MOUSE_LEFT);
      Serial.println("[MODE 2] Show Desktop clicked! (minimizing)");
      
      delay(2000);
      
      bleMouse.click(MOUSE_LEFT);
      Serial.println("[MODE 2] Show Desktop clicked! (restoring)");
      delay(300);
      
      moveToCenter();
      delay(200);
      Serial.println("[MODE 2] Moved to center.");
      
      nextShowDesktopInterval = random(SHOW_DESKTOP_MIN_INTERVAL, SHOW_DESKTOP_MAX_INTERVAL + 1);
      lastShowDesktop = millis();
      Serial.printf("[MODE 2] Next Show Desktop in %lu seconds\n", nextShowDesktopInterval / 1000);
    }
    
    // Complex motion: Variable Oval + Smoothed Brownian noise
    if (now - lastMouseAction >= BROWNIAN_INTERVAL) {
      float ovalX = 0;
      float ovalY = 0;
      if (OVAL_ENABLED) {
        float currentA = OVAL_A_BASE + OVAL_VARIATION * sin(ovalMorphAngle);
        float currentB = OVAL_B_BASE + OVAL_VARIATION * cos(ovalMorphAngle * 0.7);
        
        ovalX = currentA * cos(ovalAngle);
        ovalY = currentB * sin(ovalAngle);
        
        ovalAngle += OVAL_SPEED;
        ovalMorphAngle += OVAL_MORPH_SPEED;
        if (ovalAngle > 2 * PI) ovalAngle -= 2 * PI;
        if (ovalMorphAngle > 2 * PI) ovalMorphAngle -= 2 * PI;
      }
      
      float rawBrownianX = random(-BROWNIAN_AMPLITUDE, BROWNIAN_AMPLITUDE + 1);
      float rawBrownianY = random(-BROWNIAN_AMPLITUDE, BROWNIAN_AMPLITUDE + 1);
      
      smoothedX = SMOOTHING_FACTOR * rawBrownianX + (1 - SMOOTHING_FACTOR) * smoothedX;
      smoothedY = SMOOTHING_FACTOR * rawBrownianY + (1 - SMOOTHING_FACTOR) * smoothedY;
      
      int totalX = (int)(ovalX + smoothedX);
      int totalY = (int)(ovalY + smoothedY);
      bleMouse.move(totalX, totalY);
      lastMouseAction = now;
    }
  }
}

// ═══════════════════════════════════════════════════════════════════════════
// TOUCH HANDLERS
// ═══════════════════════════════════════════════════════════════════════════
void checkMovementTouch(unsigned long now) {
  int touchValue = touchRead(MOVEMENT_TOUCH_PIN);
  bool isTouched = touchValue < TOUCH_THRESHOLD;
  
  if (isTouched && !wasMovementTouched) {
    if (now - lastMovementTouchTime > DOUBLE_TAP_TIME) movementTouchCount = 0;
    
    movementTouchCount++;
    lastMovementTouchTime = now;
    Serial.printf("[MOVEMENT TOUCH] %d/2 (Val: %d)\n", movementTouchCount, touchValue);
    
    if (movementTouchCount >= 2) {
      // Toggle movement mode
      currentMovementMode = (currentMovementMode == 1) ? 2 : 1;
      Serial.printf("\n>>> MOVEMENT MODE: %s <<<\n\n", getMovementModeName(currentMovementMode));
      movementTouchCount = 0;
      
      // Show feedback (1 or 2 patterns)
      feedback.showMode(currentMovementMode);
    }
  }
  wasMovementTouched = isTouched;
}

void checkShiftTouch(unsigned long now) {
  int touchValue = touchRead(SHIFT_TOUCH_PIN);
  bool isTouched = touchValue < TOUCH_THRESHOLD;
  
  if (isTouched && !wasShiftTouched) {
    if (now - lastShiftTouchTime > DOUBLE_TAP_TIME) shiftTouchCount = 0;
    
    shiftTouchCount++;
    lastShiftTouchTime = now;
    Serial.printf("[SHIFT TOUCH] %d/2 (Val: %d)\n", shiftTouchCount, touchValue);
    
    if (shiftTouchCount >= 2) {
      // Cycle shift mode: 1 -> 2 -> 3 -> 1
      currentShiftMode = (currentShiftMode % 3) + 1;
      Serial.printf("\n>>> SHIFT MODE: %s <<<\n\n", getShiftModeName(currentShiftMode));
      shiftTouchCount = 0;
      
      // Reset shift state when mode changes
      isTakingBreak = false;
      calculateNextStateDuration();
      
      // Show feedback (1, 2, or 3 patterns)
      feedback.showMode(currentShiftMode);
    }
  }
  wasShiftTouched = isTouched;
}
