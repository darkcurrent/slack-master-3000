#ifndef BATTERY_MANAGER_H
#define BATTERY_MANAGER_H

#include <Arduino.h>
#include "BleMouse.h"
#include <Preferences.h>

class BatteryManager {
public:
    BatteryManager();
    
    // Initialize with pointer to BleMouse instance
    void begin(BleMouse* mouse, bool testMode = false);
    
    // Call this in loop()
    void update(unsigned long now);
    
    // Get current level
    uint8_t getLevel();

    // Set battery level manually (mostly for testing/reset)
    void setLevel(uint8_t level);

private:
    BleMouse* _mouse;
    Preferences _prefs;
    bool _testMode;
    
    uint8_t _batteryLevel;
    unsigned long _lastBatteryUpdate;
    
    // Constants
    const char* _nvmNamespace = "slackmaster";
    const char* _nvmKey = "batt";
    
    // Timing constants (defaults, can be overridden by test mode)
    unsigned long _dropInterval;
    unsigned long _currentDropInterval; // New: Randomized for next drop

    // Random interval range (ms)
    // Production: 45 min to 90 min per 1% drop
    const unsigned long _dropMinProd = 2700000; 
    const unsigned long _dropMaxProd = 5400000;
    
    // Test: 1 sec to 5 sec
    const unsigned long _dropMinTest = 1000;
    const unsigned long _dropMaxTest = 5000;
    
    void saveLevel();
    void simulateBatteryReplacement();
    uint8_t mapToRealisticCurve(uint8_t internalLevel); // New: LUT
};

#endif
