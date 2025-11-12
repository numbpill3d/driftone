/*
 * DriftRiff Mini - Touchscreen Handler Implementation
 */

#include "touchscreen.h"
#include "ui.h"

TouchHandler::TouchHandler() {
  touchScreen = nullptr;
  display = nullptr;
  lastTouchTime = 0;
  lastTouchX = -1;
  lastTouchY = -1;
}

void TouchHandler::init(TouchScreen* ts, Adafruit_ILI9341* tft) {
  touchScreen = ts;
  display = tft;
  Serial.println("Touch handler initialized");
}

TSPoint TouchHandler::getTouch() {
  if (!touchScreen) {
    return TSPoint(0, 0, 0);
  }
  
  TSPoint p = touchScreen->getPoint();
  
  // Restore pins for TFT use (ESP32 specific)
  // Note: GPIO34 is input-only, so we only set XM to OUTPUT
  pinMode(XM, OUTPUT);
  // YP (GPIO34) is input-only on ESP32, no need to set mode
  
  return p;
}

TouchAction TouchHandler::processTouchInput(int rawX, int rawY) {
  TouchAction action;
  action.type = TOUCH_NONE;
  action.track = -1;
  action.step = -1;
  
  // Map raw coordinates to screen coordinates
  int screenX = mapTouchX(rawX);
  int screenY = mapTouchY(rawY);
  
  action.x = screenX;
  action.y = screenY;
  
  Serial.print("Touch: Raw(");
  Serial.print(rawX);
  Serial.print(",");
  Serial.print(rawY);
  Serial.print(") -> Screen(");
  Serial.print(screenX);
  Serial.print(",");
  Serial.print(screenY);
  Serial.println(")");
  
  // Check if touch is in grid area
  int track, step;
  if (screenX >= GRID_START_X && screenY >= GRID_START_Y) {
    // Calculate grid position
    int relX = screenX - GRID_START_X;
    int relY = screenY - GRID_START_Y;
    
    step = relX / (STEP_WIDTH + STEP_SPACING);
    track = relY / (STEP_HEIGHT + TRACK_SPACING);
    
    // Validate grid bounds and check if within step bounds
    if (step >= 0 && step < 16 && track >= 0 && track < 6) {
      int stepX = step * (STEP_WIDTH + STEP_SPACING);
      int stepY = track * (STEP_HEIGHT + TRACK_SPACING);
      
      if (relX >= stepX && relX < stepX + STEP_WIDTH &&
          relY >= stepY && relY < stepY + STEP_HEIGHT) {
        action.type = TOUCH_GRID;
        action.track = track;
        action.step = step;
        
        Serial.print("Grid touch - Track: ");
        Serial.print(track);
        Serial.print(", Step: ");
        Serial.println(step);
        
        return action;
      }
    }
  }
  
  // Check control buttons
  if (screenY >= CONTROL_Y && screenY <= CONTROL_Y + 25) {
    if (screenX >= BPM_UP_X && screenX <= BPM_UP_X + 30) {
      action.type = TOUCH_BPM_UP;
      Serial.println("BPM Up touched");
    }
    else if (screenX >= BPM_DOWN_X && screenX <= BPM_DOWN_X + 30) {
      action.type = TOUCH_BPM_DOWN;
      Serial.println("BPM Down touched");
    }
    else if (screenX >= PLAY_X && screenX <= PLAY_X + 60) {
      action.type = TOUCH_PLAY_PAUSE;
      Serial.println("Play/Pause touched");
    }
  }
  
  return action;
}

int TouchHandler::mapTouchX(int rawX) {
  // Map raw touch X to screen X coordinate
  return map(rawX, TS_MINX, TS_MAXX, 0, 320);
}

int TouchHandler::mapTouchY(int rawY) {
  // Map raw touch Y to screen Y coordinate  
  return map(rawY, TS_MINY, TS_MAXY, 0, 240);
}

void TouchHandler::calibrate() {
  if (!display || !touchScreen) return;

  Serial.println("Starting touch calibration...");

  display->fillScreen(ILI9341_BLACK);
  display->setTextColor(ILI9341_WHITE);
  display->setTextSize(2);
  display->setCursor(40, 100);
  display->println("CALIBRATION");
  display->setTextSize(1);
  display->setCursor(30, 130);
  display->println("Touch calibration points");
  display->setCursor(30, 145);
  display->println("when they appear...");

  delay(2000);

  // Calibration points (screen coordinates)
  int calPoints[][2] = {
    {30, 30},      // Top-left
    {290, 30},     // Top-right
    {290, 210},    // Bottom-right
    {30, 210},     // Bottom-left
    {160, 120}     // Center
  };

  int rawX[5], rawY[5];

  // Collect touch points
  for (int i = 0; i < 5; i++) {
    display->fillScreen(ILI9341_BLACK);
    display->setTextSize(1);
    display->setCursor(80, 110);
    display->print("Touch the target (");
    display->print(i + 1);
    display->print("/5)");

    // Draw target crosshair
    int cx = calPoints[i][0];
    int cy = calPoints[i][1];
    display->drawFastHLine(cx - 10, cy, 20, ILI9341_RED);
    display->drawFastVLine(cx, cy - 10, 20, ILI9341_RED);
    display->drawCircle(cx, cy, 5, ILI9341_RED);

    // Wait for touch
    TSPoint p;
    do {
      p = touchScreen->getPoint();
      pinMode(XM, OUTPUT);
      delay(50);
    } while (p.z < 10 || p.z > 1000);

    rawX[i] = p.x;
    rawY[i] = p.y;

    // Visual feedback
    display->fillCircle(cx, cy, 8, ILI9341_GREEN);
    delay(500);

    // Wait for release
    do {
      p = touchScreen->getPoint();
      pinMode(XM, OUTPUT);
      delay(50);
    } while (p.z > 10);

    Serial.print("Point ");
    Serial.print(i);
    Serial.print(": Raw(");
    Serial.print(rawX[i]);
    Serial.print(",");
    Serial.print(rawY[i]);
    Serial.println(")");
  }

  // Calculate calibration values (simple min/max method)
  // Note: This is a simplified calibration. For better accuracy,
  // use a full affine transformation matrix
  int minX = 9999, maxX = 0, minY = 9999, maxY = 0;

  for (int i = 0; i < 4; i++) { // Use first 4 corner points
    if (rawX[i] < minX) minX = rawX[i];
    if (rawX[i] > maxX) maxX = rawX[i];
    if (rawY[i] < minY) minY = rawY[i];
    if (rawY[i] > maxY) maxY = rawY[i];
  }

  // Display results
  display->fillScreen(ILI9341_BLACK);
  display->setTextColor(ILI9341_GREEN);
  display->setTextSize(2);
  display->setCursor(60, 80);
  display->println("CALIBRATED!");
  display->setTextSize(1);
  display->setCursor(40, 120);
  display->print("X range: ");
  display->print(minX);
  display->print(" - ");
  display->println(maxX);
  display->setCursor(40, 135);
  display->print("Y range: ");
  display->print(minY);
  display->print(" - ");
  display->println(maxY);
  display->setCursor(30, 160);
  display->println("Update touchscreen.h with");
  display->setCursor(30, 175);
  display->println("these values:");
  display->setTextColor(ILI9341_YELLOW);
  display->setCursor(30, 195);
  display->print("#define TS_MINX ");
  display->println(minX);
  display->setCursor(30, 205);
  display->print("#define TS_MAXX ");
  display->println(maxX);
  display->setCursor(30, 215);
  display->print("#define TS_MINY ");
  display->println(minY);
  display->setCursor(30, 225);
  display->print("#define TS_MAXY ");
  display->println(maxY);

  Serial.println("\n=== CALIBRATION COMPLETE ===");
  Serial.println("Add these values to touchscreen.h:");
  Serial.print("#define TS_MINX ");
  Serial.println(minX);
  Serial.print("#define TS_MAXX ");
  Serial.println(maxX);
  Serial.print("#define TS_MINY ");
  Serial.println(minY);
  Serial.print("#define TS_MAXY ");
  Serial.println(maxY);
  Serial.println("============================\n");

  delay(10000); // Show results for 10 seconds
}

bool TouchHandler::isValidTouch(TSPoint p) {
  // Check if touch point is within reasonable bounds
  return (p.z >= 10 && p.z <= 1000 &&
          p.x >= TS_MINX && p.x <= TS_MAXX &&
          p.y >= TS_MINY && p.y <= TS_MAXY);
}
