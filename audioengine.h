/*
 * DRIFTONE MINI - Audio Engine Module
 *
 * PWM-based audio output system that handles sample playback and mixing.
 * Uses ESP32's built-in LEDC (LED Control) peripheral for high-speed PWM
 * to generate audio output on GPIO25.
 *
 * Features:
 * - ~22kHz sample rate PWM audio output
 * - Polyphonic playback (up to 4 concurrent samples)
 * - Software mixing with per-sample volume control
 * - Automatic sample clipping to prevent distortion
 * - Real-time buffer management
 *
 * Architecture:
 * The audio engine maintains a pool of 4 active sample slots. When a sample
 * is triggered, it's assigned to the first available slot. The update()
 * function is called continuously from the main loop and handles:
 * 1. Checking if it's time for the next audio sample (at sample rate)
 * 2. Mixing all active samples together
 * 3. Outputting the mixed result via PWM
 *
 * Audio Output Circuit:
 * GPIO25 → [1kΩ resistor] → [10μF capacitor] → 3.5mm Jack Tip
 * The RC circuit filters the PWM and blocks DC offset.
 *
 * Limitations:
 * - Maximum 4 concurrent samples (MAX_CONCURRENT_SAMPLES)
 * - If more than 4 tracks trigger simultaneously, some will be dropped
 * - No FIFO queue - first-come, first-served slot assignment
 * - 8-bit audio resolution (0-255 values)
 */

#ifndef AUDIOENGINE_H
#define AUDIOENGINE_H

#include <Arduino.h>

// ============================================================================
// AUDIO ENGINE CONFIGURATION
// ============================================================================

#define AUDIO_OUTPUT_PIN 25          // ESP32 GPIO for PWM audio output
#define SAMPLE_RATE 22050            // Samples per second (~CD quality / 2)
#define AUDIO_BUFFER_SIZE 512        // Output buffer size in bytes
#define MAX_CONCURRENT_SAMPLES 4     // Maximum polyphony

// ============================================================================
// AUDIO SAMPLE STRUCTURE
// ============================================================================

// Represents one active sample being played
struct AudioSample {
  uint8_t* data;        // Pointer to raw sample data (8-bit unsigned mono)
  uint32_t size;        // Total size of sample in bytes
  uint32_t position;    // Current playback position within sample
  bool active;          // Is this slot currently playing a sample?
  float volume;         // Volume multiplier (0.0 = silent, 1.0 = full)
};

// ============================================================================
// AUDIO ENGINE CLASS
// ============================================================================

class AudioEngine {
private:
  // PWM timing control
  unsigned long lastSampleTime;    // Microsecond timestamp of last sample output
  unsigned long sampleInterval;    // Microseconds between samples (1/SAMPLE_RATE)

  // Buffer management
  uint8_t outputBuffer[AUDIO_BUFFER_SIZE];  // Mixed audio output buffer
  int bufferPosition;                       // Current position in output buffer

  // Sample slot management
  AudioSample activeSamples[MAX_CONCURRENT_SAMPLES];  // Pool of active samples
  bool isInitialized;                                 // Init complete flag

  // Internal mixing functions
  void mixSamples();                    // Mix all active samples into buffer
  uint8_t clipSample(int16_t sample);   // Clamp values to 0-255 range

public:
  AudioEngine();

  // Initialization
  void init();    // Initialize PWM audio output (must be called in setup())

  // Real-time audio processing
  void update();  // Must be called continuously from main loop for audio output

  // Sample playback control
  void playSample(uint8_t* sampleData, uint32_t sampleSize, float volume = 1.0);
  void stopAllSamples();            // Stop all currently playing samples
  void setMasterVolume(float volume); // Adjust volume of all active samples

  // Status
  bool isPlaying();  // Returns true if any samples are currently playing
};

#endif
