#include "battery_manager.h"

// ═══════════════════════════════════════════════════════════════════════════
// LOGITECH DISCHARGE CURVE LUT
// ═══════════════════════════════════════════════════════════════════════════
// Maps Internal Capacity (0-100) -> Reported Percentage (0-100)
// Designed to mimic "premium" feeling:
// - Holds 100% for a long time (Internal 90-100 -> Reported 100)
// - Slow, steady drop in the middle (Plateau)
// - Faster drop at the end (Panic zone)
static const uint8_t DISCHARGE_LUT[101] = {
    0,   1,   1,   2,   2,   3,   3,   4,   4,   5,   // 0-9
    5,   6,   6,   7,   7,   8,   8,   9,   10,  10,  // 10-19
    10,  11,  11,  12,  12,  13,  13,  14,  15,  15,  // 20-29 (Accelerates slightly)
    16,  16,  17,  18,  18,  19,  20,  21,  22,  23,  // 30-39
    24,  25,  26,  27,  28,  29,  30,  31,  33,  34,  // 40-49
    35,  37,  38,  40,  41,  43,  45,  47,  49,  51,  // 50-59 (Linear-ish mid range)
    53,  55,  57,  59,  61,  63,  65,  68,  70,  72,  // 60-69
    74,  76,  79,  81,  83,  85,  88,  90,  92,  94,  // 70-79
    95,  96,  97,  98,  99,  100, 100, 100, 100, 100, // 80-89 (Approaching full)
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, // 90-99 (Stay at 100 forever)
    100                                               // 100
};

BatteryManager::BatteryManager() : _mouse(nullptr), _batteryLevel(100), _lastBatteryUpdate(0) {}

void BatteryManager::begin(BleMouse* mouse, bool testMode) {
    _mouse = mouse;
    _testMode = testMode;
    
    // Initialize Preferences
    _prefs.begin(_nvmNamespace, false); // Read-write mode
    
    // Load stored internal battery level
    _batteryLevel = _prefs.getUChar(_nvmKey, 100);
    
    Serial.printf("[BATTERY] Initialized. Internal Level: %d%% (Source: %s)\n", 
        _batteryLevel, _prefs.isKey(_nvmKey) ? "NVM" : "Default");

    // If we started with a dead battery, we need to replace it immediately
    if (_batteryLevel == 0) {
        Serial.println("[BATTERY] Found dead battery on startup!");
        simulateBatteryReplacement();
    }
    
    // Set initial normalized level on BLE service
    if (_mouse) {
        _mouse->setBatteryLevel(mapToRealisticCurve(_batteryLevel));
    }
    
    // Set initial random interval
    unsigned long minI = _testMode ? _dropMinTest : _dropMinProd;
    unsigned long maxI = _testMode ? _dropMaxTest : _dropMaxProd;
    _currentDropInterval = random(minI, maxI);
    
    Serial.printf("[BATTERY] Next drop in: %lu s\n", _currentDropInterval / 1000);
    
    _lastBatteryUpdate = millis();
}

void BatteryManager::update(unsigned long now) {
    if (!_mouse) return;

    if (now - _lastBatteryUpdate >= _currentDropInterval) {
        _lastBatteryUpdate = now;
        
        if (_batteryLevel > 0) {
            _batteryLevel--;
            uint8_t reportedLevel = mapToRealisticCurve(_batteryLevel);
            
            _mouse->setBatteryLevel(reportedLevel);
            saveLevel(); // Save internal level
            
            Serial.printf("[BATTERY] Internal: %d%% -> Reported: %d%%\n", _batteryLevel, reportedLevel);
            
            if (_batteryLevel == 0) {
                simulateBatteryReplacement();
            } else {
                // Calculate NEXT random interval
                unsigned long minI = _testMode ? _dropMinTest : _dropMinProd;
                unsigned long maxI = _testMode ? _dropMaxTest : _dropMaxProd;
                _currentDropInterval = random(minI, maxI);
                // Serial.printf("[BATTERY] Next drop in: %lu s\n", _currentDropInterval / 1000);
            }
        }
    }
}

uint8_t BatteryManager::getLevel() {
    return mapToRealisticCurve(_batteryLevel);
}

void BatteryManager::setLevel(uint8_t level) {
    _batteryLevel = level;
    if (_mouse) _mouse->setBatteryLevel(mapToRealisticCurve(_batteryLevel));
    saveLevel();
}

void BatteryManager::saveLevel() {
    _prefs.putUChar(_nvmKey, _batteryLevel);
}

// Applies the LUT to get the "Psychological" battery percentage
uint8_t BatteryManager::mapToRealisticCurve(uint8_t internalLevel) {
    if (internalLevel > 100) internalLevel = 100;
    return DISCHARGE_LUT[internalLevel];
}

void BatteryManager::simulateBatteryReplacement() {
    Serial.println("\n╔════════════════════════════════════════╗");
    Serial.println("║          BATTERY DEPLETED! 🪫          ║");
    Serial.println("╚════════════════════════════════════════╝");
    Serial.println("[BATTERY] Device dying... Disconnecting BLE.");
    
    // 1. Disconnect
    _mouse->end();
    
    // 2. Simulate random human delay for finding batteries
    // 30 seconds to 2 minutes
    unsigned long replacementTime = random(30000, 120000);
    Serial.printf("[BATTERY] User finding new AA batteries... (Wait: %lu ms)\n", replacementTime);
    
    // Blocking delay to simulate device being OFF
    delay(replacementTime);
    
    // 3. "Insert" new batteries
    Serial.println("[BATTERY] New batteries inserted! Powering up...");
    _batteryLevel = 100;
    saveLevel();
    
    // 4. Restart the device to simulate a fresh boot
    // This ensures a clean state for BLE and everything
    Serial.println("[SYSTEM] Rebooting...");
    delay(1000);
    ESP.restart();
}
