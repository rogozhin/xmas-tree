#ifndef NYT_COLOR_h
#define NYT_COLOR_h

#include <FastLED.h>

// Colors in `leds` are ordinary sRGB, as on a screen. WS2812 output is linear: 0x80 gives half of
// the light, which looks much brighter than a half, so mixed colors come out pale and shifted.
// Every frame is converted to the light levels the strip needs:
// level = (color / 255) ^ gamma * correction * brightness

struct ColorSettings {
  CRGB correction; // levels of the channels that look white together
  float gamma;
  uint8_t brightness;
};

void colorSetup(uint8_t brightness);
void colorSetBrightness(uint8_t brightness);
void colorSetCorrection(CRGB correction);
void colorSetGamma(float gamma);
ColorSettings colorGetSettings();

// Convert and send `leds` to the strip. Use it instead of FastLED.show()
void ledsShow();

// sRGB color for raw light levels (FastLED rainbow, sound levels)
CRGB colorFromLevels(CRGB levels);

// Every fade step halves the light. Black when the strip is not able to keep the hue
CRGB fadeColor(CRGB color, uint8_t fade, uint8_t maxFade);

#endif
