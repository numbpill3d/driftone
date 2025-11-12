/*
 * DRIFTONE MINI - Sequencer Module
 *
 * Core step sequencer logic that manages pattern storage, playback timing,
 * and BPM control. This module is the "brain" of the beat sequencer.
 *
 * Features:
 * - 6 independent tracks (KICK, SNARE, HIHAT, PERC, BASS, LEAD)
 * - 16 steps per pattern (one bar of 16th notes at 4/4 time)
 * - Variable BPM from 60-200 with 5 BPM increment steps
 * - Play/pause control
 * - Per-step activation/deactivation
 * - Pattern clear functions (per track or all)
 * - Default demo pattern for immediate playback
 *
 * Architecture:
 * The sequencer uses a simple 2D boolean array [tracks][steps] to store
 * which steps are active. The main loop calls nextStep() at BPM-defined
 * intervals, and the audio engine queries isStepActive() to trigger samples.
 */

#ifndef SEQUENCER_H
#define SEQUENCER_H

#include <Arduino.h>

// ============================================================================
// SEQUENCER CONFIGURATION
// ============================================================================

#define NUM_TRACKS 6         // Number of instrument tracks (6 samples)
#define NUM_STEPS 16         // Steps per pattern (16th note grid)
#define DEFAULT_BPM 120      // Starting tempo
#define MIN_BPM 60           // Minimum tempo (slow)
#define MAX_BPM 200          // Maximum tempo (fast)

// ============================================================================
// SEQUENCER CLASS
// ============================================================================

class Sequencer {
private:
  // Pattern storage: 6 tracks × 16 steps boolean grid
  // True = step is active (will trigger sample)
  // False = step is inactive (silent)
  bool steps[NUM_TRACKS][NUM_STEPS];

  int currentStep;    // Current playback position (0-15)
  int bpm;            // Current tempo (beats per minute)
  bool isRunning;     // Playback state (true = playing, false = paused)

public:
  Sequencer();

  // Initialization
  void init();        // Set up default demo pattern

  // Step advancement
  void nextStep();    // Advance to next step (respects isRunning flag)
  void reset();       // Reset playback position to step 0

  // Step control functions
  bool isStepActive(int track, int step);           // Query if step is active
  void toggleStep(int track, int step);             // Toggle step on/off
  void setStep(int track, int step, bool active);   // Set step to specific state
  void clearTrack(int track);                       // Clear entire track
  void clearAll();                                  // Clear all tracks

  // Playback control
  void togglePlayback();  // Toggle between play and pause
  void play();            // Start playback
  void pause();           // Pause playback
  bool isPlaying();       // Get current playback state

  // Tempo control
  void setBPM(int newBPM);   // Set specific BPM (clamped to MIN/MAX)
  void increaseBPM();        // Increase BPM by 5
  void decreaseBPM();        // Decrease BPM by 5
  int getBPM();              // Get current BPM

  // Data access
  int getCurrentStep();                            // Get current step position
  bool (*getSteps())[NUM_STEPS] { return steps; }  // Get pointer to pattern array
};

#endif
