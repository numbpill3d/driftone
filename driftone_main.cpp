/*
 * DRIFTONE MINI - ESP32 Lo-Fi Beat Sequencer
 * Main Application File
 *
 * A handheld 6-track step sequencer with touchscreen control,
 * inspired by Elektron Model:Samples. Features 16-step sequencing,
 * PWM audio output, and microSD sample loading.
 *
 * Hardware:
 * - ESP32 Development Board
 * - Adafruit ILI9341 2.8" TFT Touchscreen (320x240)
 * - microSD Card (FAT32, samples stored as 8-bit .raw files)
 * - PWM Audio Output via GPIO25
 *
 * Architecture:
 * This file contains the Arduino setup() and loop() functions that:
 * 1. Initialize all hardware modules (display, SD, touch, audio)
 * 2. Load audio samples from SD card
 * 3. Run the main timing loop for sequencer and audio engine
 * 4. Handle touch input and route actions to appropriate modules
 */

#include <SPI.h>
#include <SD.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <TouchScreen.h>

#include "sequencer.h"
#include "ui.h"
#include "audioengine.h"
#include "sdloader.h"
#include "touchscreen.h"

// ============================================================================
// PIN DEFINITIONS
// ============================================================================

// ILI9341 TFT Display (SPI Interface)
#define TFT_CS     5    // Chip Select
#define TFT_RST    4    // Reset
#define TFT_DC     2    // Data/Command
#define TFT_MOSI   23   // SPI Data Out
#define TFT_CLK    18   // SPI Clock
#define TFT_MISO   19   // SPI Data In

// SD Card (Shares SPI bus with TFT)
#define SD_CS      15   // Chip Select (separate from TFT)

// Touch Pressure Thresholds
// Valid touch events must fall within this pressure range
#define MINPRESSURE 10    // Minimum pressure to register as touch
#define MAXPRESSURE 1000  // Maximum pressure (prevent false readings)

// ============================================================================
// GLOBAL OBJECTS
// ============================================================================

// Display driver (hardware SPI for fast rendering)
Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_MOSI, TFT_CLK, TFT_RST, TFT_MISO);

// Touchscreen driver (300Ω is typical resistance for most resistive screens)
TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);

// Core modules
Sequencer sequencer;        // Step sequencer logic and pattern storage
UI ui;                      // Display rendering and visual feedback
AudioEngine audioEngine;    // PWM audio output and sample mixing
SDLoader sdLoader;          // SD card sample loading and management
TouchHandler touchHandler;  // Touch input processing and calibration

// ============================================================================
// TIMING VARIABLES
// ============================================================================

unsigned long lastStepTime = 0;     // Timestamp of last sequencer step advance
unsigned long stepInterval = 125;   // Milliseconds per step (120 BPM default)
                                    // Formula: 60000ms / (BPM * 4) = 125ms at 120 BPM

// ============================================================================
// SETUP - Hardware Initialization
// ============================================================================
// Runs once at power-on or reset. Initializes all hardware peripherals
// and modules in the correct order.
void setup() {
  // Start serial communication for debugging (115200 baud)
  Serial.begin(115200);
  Serial.println("DRIFTONE MINI Starting...");
  Serial.println("Initializing hardware...\n");

  // Initialize TFT display
  Serial.print("TFT Display... ");
  tft.begin();
  tft.setRotation(3); // Set to landscape mode (320x240)
  tft.fillScreen(ILI9341_BLACK);
  Serial.println("OK");

  // Initialize SD card (critical for sample loading)
  Serial.print("SD Card... ");
  if (!SD.begin(SD_CS)) {
    Serial.println("FAILED!");
    // Display error message and halt
    tft.setCursor(10, 10);
    tft.setTextColor(ILI9341_RED);
    tft.setTextSize(2);
    tft.println("SD CARD ERROR");
    tft.setTextSize(1);
    tft.setCursor(10, 40);
    tft.println("Check:");
    tft.println("- SD card inserted");
    tft.println("- FAT32 format");
    tft.println("- Wiring connections");
    while (1); // Halt execution
  }
  Serial.println("OK");

  // Initialize all software modules
  Serial.print("Sequencer... ");
  sequencer.init();
  Serial.println("OK");

  Serial.print("UI Module... ");
  ui.init(&tft);
  Serial.println("OK");

  Serial.print("Audio Engine... ");
  audioEngine.init();
  Serial.println("OK");

  Serial.print("SD Loader... ");
  sdLoader.init();
  Serial.println("OK");

  Serial.print("Touch Handler... ");
  touchHandler.init(&ts, &tft);
  Serial.println("OK");

  // Load all 6 audio samples from SD card
  Serial.println("\nLoading samples from SD card:");
  if (!sdLoader.loadAllSamples()) {
    Serial.println("WARNING: Some samples failed to load");
    Serial.println("Device will continue but missing samples won't play");
  }

  // Draw the initial user interface
  Serial.println("\nDrawing interface...");
  ui.drawInterface();
  ui.updateGrid(sequencer.getSteps(), sequencer.getCurrentStep());

  Serial.println("\n========================================");
  Serial.println("DRIFTONE MINI Ready!");
  Serial.println("Touch the grid to create beats!");
  Serial.println("========================================\n");
}

// ============================================================================
// MAIN LOOP - Real-time Event Processing
// ============================================================================
// Runs continuously at maximum speed. Handles three main tasks:
// 1. Sequencer timing - advances steps and triggers samples based on BPM
// 2. Touch input - processes user interactions with grid and controls
// 3. Audio engine - outputs PWM audio samples at ~22kHz rate
void loop() {
  unsigned long currentTime = millis();

  // -------------------------------------------------------------------------
  // SEQUENCER TIMING
  // -------------------------------------------------------------------------
  // Check if enough time has elapsed for the next step based on current BPM.
  // At 120 BPM, each 16th note step is 125ms apart.
  if (currentTime - lastStepTime >= stepInterval) {
    lastStepTime = currentTime;

    // Advance to next step (automatically wraps from 15 to 0)
    // Note: nextStep() respects the play/pause state internally
    sequencer.nextStep();

    // Trigger samples for all active steps in the current step position
    // Check all 6 tracks to see if they have a trigger at this step
    for (int track = 0; track < 6; track++) {
      if (sequencer.isStepActive(track, sequencer.getCurrentStep())) {
        // Retrieve the sample data for this track
        uint8_t* sampleData = sdLoader.getSampleData(track);
        uint32_t sampleSize = sdLoader.getSampleSize(track);

        // Only play if sample was successfully loaded
        if (sampleData && sampleSize > 0) {
          audioEngine.playSample(sampleData, sampleSize);
        }
      }
    }

    // Update visual display to show current step position
    ui.updateGrid(sequencer.getSteps(), sequencer.getCurrentStep());
    ui.updateBPM(sequencer.getBPM());
  }

  // -------------------------------------------------------------------------
  // TOUCH INPUT PROCESSING
  // -------------------------------------------------------------------------
  // Check for touch events and route them to appropriate handlers.
  // Pressure threshold filtering prevents false touches.
  TSPoint p = touchHandler.getTouch();
  if (p.z > MINPRESSURE && p.z < MAXPRESSURE) {
    // Process raw touch coordinates and determine what was touched
    TouchAction action = touchHandler.processTouchInput(p.x, p.y);

    // Route action to appropriate module based on touch type
    switch (action.type) {
      case TOUCH_GRID:
        // User touched a grid square - toggle the step on/off
        sequencer.toggleStep(action.track, action.step);
        ui.updateGrid(sequencer.getSteps(), sequencer.getCurrentStep());
        break;

      case TOUCH_BPM_UP:
        // Increase tempo by 5 BPM (max 200 BPM)
        sequencer.increaseBPM();
        stepInterval = 60000 / (sequencer.getBPM() * 4); // Recalculate timing
        ui.updateBPM(sequencer.getBPM());
        break;

      case TOUCH_BPM_DOWN:
        // Decrease tempo by 5 BPM (min 60 BPM)
        sequencer.decreaseBPM();
        stepInterval = 60000 / (sequencer.getBPM() * 4); // Recalculate timing
        ui.updateBPM(sequencer.getBPM());
        break;

      case TOUCH_PLAY_PAUSE:
        // Toggle playback state (running/paused)
        sequencer.togglePlayback();
        ui.updatePlayState(sequencer.isPlaying());
        break;

      default:
        // Touch location doesn't match any interactive element
        break;
    }

    // Simple debounce delay to prevent multiple triggers from single touch
    delay(50);
  }

  // -------------------------------------------------------------------------
  // AUDIO ENGINE UPDATE
  // -------------------------------------------------------------------------
  // Continuously mix active samples and output to PWM at sample rate (~22kHz).
  // This must be called as frequently as possible to maintain audio quality.
  audioEngine.update();
}
