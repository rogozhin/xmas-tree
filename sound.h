#ifndef NYT_SOUND_h
#define NYT_SOUND_h

#include <Arduino.h>

// Levels are relative to the recent music: 0 - silence, 255 - the loudest moment
#define SPECTRUM_BANDS 12

struct SoundLevels {
  uint8_t bass = 0;
  uint8_t mid = 0;
  uint8_t treble = 0;

  // The strongest pitch inside of the band: 0 - the lowest, 255 - the highest
  uint8_t bassPitch = 0;
  uint8_t midPitch = 0;
  uint8_t treblePitch = 0;

  uint8_t spectrum[SPECTRUM_BANDS] = {}; // from low to high, about a half of an octave each
};

void soundSetup(void (*getSoundHandlerFunc)(SoundLevels levels));
void soundLoop();
void setSoundStatus(bool status);

#endif
