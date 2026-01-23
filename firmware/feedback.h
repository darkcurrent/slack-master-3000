/**
 * ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                     SLACKMASTER 3000 - FEEDBACK MODULE                     ║
 * ║                    Visual mode indication via mouse movement               ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝
 * 
 * Draws a "○—" (circle + line) pattern N times to indicate mode number.
 * Generic module that can be used for any mode switching feedback.
 */

#ifndef FEEDBACK_H
#define FEEDBACK_H

#include <BleMouse.h>

// ═══════════════════════════════════════════════════════════════════════════
// FEEDBACK CONFIGURATION
// ═══════════════════════════════════════════════════════════════════════════
#define FEEDBACK_CIRCLE_RADIUS 40        // Circle radius in pixels
#define FEEDBACK_LINE_LENGTH 80          // Line length in pixels
#define FEEDBACK_CIRCLE_STEPS 24         // Steps to draw circle (smoothness)
#define FEEDBACK_STEP_DELAY 8            // Delay between movement steps (ms)
#define FEEDBACK_PATTERN_PAUSE 300       // Pause between pattern repetitions (ms)
#define FEEDBACK_END_PAUSE 500           // Pause after all patterns complete (ms)

class MouseFeedback {
private:
    BleMouse* _mouse;
    int _screenWidth;
    int _screenHeight;
    float _scalingFactor;

    // Move mouse in chunks (BLE HID max = 127 per report)
    void moveChunked(int totalX, int totalY) {
        int remainingX = abs(totalX);
        int remainingY = abs(totalY);
        int signX = (totalX >= 0) ? 1 : -1;
        int signY = (totalY >= 0) ? 1 : -1;
        
        while (remainingX > 0 || remainingY > 0) {
            int stepX = min(remainingX, 127) * signX;
            int stepY = min(remainingY, 127) * signY;
            _mouse->move(stepX, stepY);
            remainingX -= abs(stepX);
            remainingY -= abs(stepY);
            delay(2);
        }
    }

    // Draw a single circle, ending at the starting point
    void drawCircle() {
        float angleStep = (2.0 * PI) / FEEDBACK_CIRCLE_STEPS;
        
        // Start from the rightmost point of the circle (0 degrees)
        // and go counter-clockwise back to start
        float prevX = FEEDBACK_CIRCLE_RADIUS;
        float prevY = 0;
        
        for (int i = 1; i <= FEEDBACK_CIRCLE_STEPS; i++) {
            float angle = angleStep * i;
            float newX = FEEDBACK_CIRCLE_RADIUS * cos(angle);
            float newY = FEEDBACK_CIRCLE_RADIUS * sin(angle);
            
            int deltaX = (int)(newX - prevX);
            int deltaY = (int)(newY - prevY);
            
            _mouse->move(deltaX, deltaY);
            delay(FEEDBACK_STEP_DELAY);
            
            prevX = newX;
            prevY = newY;
        }
    }

    // Draw a horizontal line to the right
    void drawLine() {
        // Draw line in small steps for visibility
        int steps = 8;
        int stepSize = FEEDBACK_LINE_LENGTH / steps;
        
        for (int i = 0; i < steps; i++) {
            _mouse->move(stepSize, 0);
            delay(FEEDBACK_STEP_DELAY);
        }
    }

    // Return to pattern start (undo the line movement)
    void returnToPatternStart() {
        moveChunked(-FEEDBACK_LINE_LENGTH, 0);
    }

public:
    MouseFeedback() : _mouse(nullptr), _screenWidth(1920), _screenHeight(1080), _scalingFactor(1.0) {}

    // Initialize with BLE mouse pointer and screen settings
    void begin(BleMouse* mouse, int screenWidth, int screenHeight, float scalingFactor) {
        _mouse = mouse;
        _screenWidth = screenWidth;
        _screenHeight = screenHeight;
        _scalingFactor = scalingFactor;
    }

    // Draw one complete "○—" pattern
    void drawPattern() {
        if (!_mouse || !_mouse->isConnected()) return;
        
        drawCircle();
        delay(50);
        drawLine();
    }

    // Move to top-left corner (0,0) as animation start position
    void moveToTopLeft() {
        moveChunked(-10000, -10000);
        delay(30);
        moveChunked(-2000, -2000);  // Extra nudge to ensure corner
    }

    // Show mode by drawing the pattern N times
    void showMode(int modeNumber) {
        if (!_mouse || !_mouse->isConnected()) return;
        if (modeNumber < 1 || modeNumber > 5) return;  // Safety limit
        
        Serial.printf("[FEEDBACK] Showing mode %d\n", modeNumber);
        
        // Step 1: Move to top-left corner first
        moveToTopLeft();
        delay(1000);  // Wait 1 second before starting animation
        
        // Step 2: Draw patterns
        for (int i = 0; i < modeNumber; i++) {
            drawPattern();
            
            // Always return to start after each pattern (including last)
            returnToPatternStart();
            
            if (i < modeNumber - 1) {
                delay(FEEDBACK_PATTERN_PAUSE);
            }
        }
        
        // Step 3: Wait 1 second after animation completes
        delay(1000);
        
        // Step 4: Move to center
        moveToCenter();
    }

    // Move cursor to screen center
    void moveToCenter() {
        if (!_mouse || !_mouse->isConnected()) return;
        
        // First go to top-left corner (0,0)
        moveChunked(-10000, -10000);
        delay(30);
        
        // Then move to center
        int centerX = (int)((_screenWidth / 2) * _scalingFactor);
        int centerY = (int)((_screenHeight / 2) * _scalingFactor);
        moveChunked(centerX, centerY);
        
        Serial.println("[FEEDBACK] Cursor moved to center");
    }
};

#endif // FEEDBACK_H
