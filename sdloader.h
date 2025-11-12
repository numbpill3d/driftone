/*
 * DRIFTONE MINI - SD Card Sample Loader Module
 *
 * Manages loading and storage of audio samples from microSD card.
 * Handles file I/O, memory allocation, and provides sample data to
 * the audio engine for playback.
 *
 * Features:
 * - Loads 6 predefined sample files (one per track)
 * - Dynamic memory allocation for samples (up to 32KB each)
 * - Error handling for missing/corrupted files
 * - Sample status tracking and debugging
 * - Support for custom sample loading
 *
 * Sample Format Requirements:
 * - File Format: Raw PCM (headerless)
 * - Bit Depth: 8-bit unsigned (values 0-255)
 * - Channels: Mono
 * - Sample Rate: 22,050 Hz
 * - Extension: .raw
 * - Maximum Size: 32KB (MAX_SAMPLE_SIZE)
 *
 * SD Card Structure:
 * /samples/
 *   ├── kick.raw   (Track 0 - Bass drum)
 *   ├── snare.raw  (Track 1 - Snare drum)
 *   ├── hihat.raw  (Track 2 - Hi-hat)
 *   ├── perc.raw   (Track 3 - Percussion)
 *   ├── bass.raw   (Track 4 - Bass line)
 *   └── lead.raw   (Track 5 - Lead melody)
 *
 * Memory Management:
 * Samples are stored in dynamically allocated RAM using malloc().
 * Total memory usage = sum of all loaded sample sizes (max 192KB).
 * The destructor automatically frees all allocated memory.
 */

#ifndef SDLOADER_H
#define SDLOADER_H

#include <Arduino.h>
#include <SD.h>

// ============================================================================
// SD LOADER CONFIGURATION
// ============================================================================

#define MAX_SAMPLE_SIZE     32768  // 32KB maximum per sample (~1.5 seconds at 22kHz)
#define NUM_SAMPLE_SLOTS    6      // Number of sample slots (one per track)

// ============================================================================
// SD LOADER CLASS
// ============================================================================

class SDLoader {
private:
  // Sample storage arrays (indexed by track number 0-5)
  uint8_t* sampleData[NUM_SAMPLE_SLOTS];    // Pointers to sample data in RAM
  uint32_t sampleSizes[NUM_SAMPLE_SLOTS];   // Size of each sample in bytes
  bool samplesLoaded[NUM_SAMPLE_SLOTS];     // Load status for each sample

  // Default sample file paths on SD card
  const char* sampleFiles[NUM_SAMPLE_SLOTS] = {
    "/samples/kick.raw",   // Track 0
    "/samples/snare.raw",  // Track 1
    "/samples/hihat.raw",  // Track 2
    "/samples/perc.raw",   // Track 3
    "/samples/bass.raw",   // Track 4
    "/samples/lead.raw"    // Track 5
  };

  // Internal file management
  bool loadSample(int slot, const char* filename);  // Load single sample from SD
  void freeSample(int slot);                        // Free memory for single sample

public:
  SDLoader();
  ~SDLoader();  // Destructor automatically frees all sample memory

  // Initialization
  void init();  // Initialize SD loader (call after SD.begin())

  // Batch loading
  bool loadAllSamples();    // Load all 6 default samples
  void unloadAllSamples();  // Free all samples from memory

  // Sample data access (for audio engine)
  uint8_t* getSampleData(int slot);   // Get pointer to sample data
  uint32_t getSampleSize(int slot);   // Get sample size in bytes
  bool isSampleLoaded(int slot);      // Check if sample loaded successfully

  // Debugging and utilities
  void listSamples();  // Print sample status to Serial monitor

  // Custom sample loading
  bool loadCustomSample(int slot, const char* filename);  // Load custom .raw file
};

#endif
