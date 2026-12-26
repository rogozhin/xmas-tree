#ifndef NYT_LED_SOUND_h
#define NYT_LED_SOUND_h

#include "sound.h"

// Bass is at the bottom, mids are in the middle, treble is at the top. Loudness changes brightness and
// size of a zone, pitch changes its color: red - orange, yellow - cyan, blue - violet
void ledSoundColorZones(SoundLevels levels);

// Rainbow from red (low sounds) at the bottom to violet (high sounds) at the top, every height
// is as bright as its own frequency
void ledSoundSpectrum(SoundLevels levels);

// The same spectrum, but the color of every height depends on its loudness, and all the colors move
// while the music plays. speed: 1..10, how fast they move
void ledSoundColorSpectrum(SoundLevels levels, uint8_t speed);

// Warm white tree, the louder the music, the more leds are bright
void ledSoundWhite(SoundLevels levels);

#endif
