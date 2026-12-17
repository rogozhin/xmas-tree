#include "color.h"
#include "led_settings.h"

extern CRGB leds[NUM_LEDS];
static CRGB ledsOut[NUM_LEDS];

#define FADE_STEPS 8

static ColorSettings settings = {CRGB(LED_CORRECTION), LED_GAMMA, DEFAULT_BRIGHTNESS};
static uint8_t outputLevels[3][256]; // sRGB value -> strip level, per channel
static uint8_t levelToColor[256];
static uint8_t fadeScale[FADE_STEPS];

// All factors are applied before the only rounding: the strip has few levels at low brightness
static void updateOutputLevels() {
  for (uint16_t i = 0; i < 256; i++) {
    float light = powf(i / 255.0f, settings.gamma) * settings.brightness / 255.0f;
    for (uint8_t c = 0; c < 3; c++) {
      outputLevels[c][i] = (uint8_t)(light * settings.correction.raw[c] + 0.5f);
    }
  }
}

static void updateGamma() {
  for (uint16_t i = 0; i < 256; i++) {
    levelToColor[i] = (uint8_t)(255.0f * powf(i / 255.0f, 1.0f / settings.gamma) + 0.5f);
  }
  for (uint8_t i = 0; i < FADE_STEPS; i++) {
    fadeScale[i] = (uint8_t)(255.0f * powf(2.0f, -i / settings.gamma) + 0.5f);
  }
  updateOutputLevels();
}

void colorSetup(uint8_t brightness) {
  // FastLED sends ledsOut as is: correction and brightness are already in outputLevels
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(ledsOut, NUM_LEDS);
  FastLED.setBrightness(255);
  FastLED.setCorrection(UncorrectedColor);
  FastLED.setDither(DISABLE_DITHER);
  settings.brightness = brightness;
  updateGamma();
}

void colorSetBrightness(uint8_t brightness) {
  settings.brightness = brightness;
  updateOutputLevels();
}

void colorSetCorrection(CRGB correction) {
  settings.correction = correction;
  updateOutputLevels();
}

void colorSetGamma(float gamma) {
  settings.gamma = gamma;
  updateGamma();
}

ColorSettings colorGetSettings() {
  return settings;
}

void ledsShow() {
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    for (uint8_t c = 0; c < 3; c++) {
      ledsOut[i].raw[c] = outputLevels[c][leds[i].raw[c]];
    }
  }
  FastLED.show();
}

CRGB colorFromLevels(CRGB levels) {
  return CRGB(levelToColor[levels.r], levelToColor[levels.g], levelToColor[levels.b]);
}

CRGB fadeColor(CRGB color, uint8_t fade, uint8_t maxFade) {
  if (fade >= maxFade || fade >= FADE_STEPS) {
    return CRGB::Black;
  }
  CRGB faded;
  for (uint8_t c = 0; c < 3; c++) {
    faded.raw[c] = ((uint16_t)color.raw[c] * fadeScale[fade] + 127) / 255;
    bool wasVisible = outputLevels[c][color.raw[c]] != 0;
    if (wasVisible && outputLevels[c][faded.raw[c]] == 0) {
      return CRGB::Black;
    }
  }
  return faded;
}
