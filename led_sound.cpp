#include "led_sound.h"
#include "led.h"
#include "color.h"

extern CRGB leds[NUM_LEDS];

// Everything here is in light levels, colorFromLevels() is the last step

#define MAX_FRAME_SEC 0.2f // do not jump after a pause

static float getFrameSec(uint32_t &prevTime) {
  uint32_t now = millis();
  float dt = min((now - prevTime) / 1000.0f, MAX_FRAME_SEC);
  prevTime = now;
  return dt;
}

// Smoothed level: usually fast up and slow down
static void follow(float &value, uint8_t level, float dt, float riseSec, float fallSec) {
  value += (level - value) * min(1.0f, dt / (level > value ? riseSec : fallSec));
}

/* color zones */

#define ZONE_RISE_SEC 0.12f
#define ZONE_FALL_SEC 0.6f
#define ZONE_EDGE 45
#define ZONE_MIN_LEVEL 60
#define ZONE_MIN_SIZE 25 // half of the size for the middle one
#define ZONE_GROW 75
#define ZONE_MID_GROW 45
#define ZONE_MID_CENTER 120

// distance: from the start of the zone
static uint8_t getZoneLevel(uint8_t distance, float level, uint8_t grow) {
  float size = ZONE_MIN_SIZE + level * grow / 255;
  float light = ZONE_MIN_LEVEL + level * (255 - ZONE_MIN_LEVEL) / 255;
  if (distance <= size) {
    return light;
  }
  float edge = 1 - (distance - size) / ZONE_EDGE;
  return edge > 0 ? light * edge * edge : 0;
}

#define PITCH_SEC 0.3f // how fast the color moves
#define PITCH_MIN_LEVEL 50 // a quiet zone keeps its color
#define ZONES 3
#define TOP_SATURATION 215 // pure blue is too dark

struct ColorZone {
  uint8_t hueFrom; // the lowest pitch
  uint8_t hueTo;
  float level;
  float pitch;
};
static ColorZone colorZones[ZONES] = {
  {0, 32, 0, 128}, // red - orange
  {56, 128, 0, 128}, // yellow - cyan
  {155, 195, 0, 128}, // blue - violet
};
static uint32_t colorZonesTime = 0;

static void updateColorZone(ColorZone &zone, uint8_t level, uint8_t pitch, float dt) {
  follow(zone.level, level, dt, ZONE_RISE_SEC, ZONE_FALL_SEC);
  if (level >= PITCH_MIN_LEVEL) {
    follow(zone.pitch, pitch, dt, PITCH_SEC, PITCH_SEC);
  }
}

// Blue and violet are slightly pale to be brighter
static uint8_t getSaturation(float hue) {
  return 255 - constrain((hue - 128) / 32, 0.0f, 1.0f) * (255 - TOP_SATURATION);
}

void ledSoundColorZones(SoundLevels levels) {
  float dt = getFrameSec(colorZonesTime);
  updateColorZone(colorZones[0], levels.bass, levels.bassPitch, dt);
  updateColorZone(colorZones[1], levels.mid, levels.midPitch, dt);
  updateColorZone(colorZones[2], levels.treble, levels.treblePitch, dt);

  float hues[ZONES];
  for (uint8_t n = 0; n < ZONES; n++) {
    const ColorZone &zone = colorZones[n];
    hues[n] = zone.hueFrom + (zone.hueTo - zone.hueFrom) * zone.pitch / 255;
  }

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t z = ledPositions[i].z;
    uint8_t lights[ZONES] = {
      getZoneLevel(z, colorZones[0].level, ZONE_GROW),
      getZoneLevel(abs(z - ZONE_MID_CENTER), colorZones[1].level, ZONE_MID_GROW),
      getZoneLevel(255 - z, colorZones[2].level, ZONE_GROW)
    };
    // Between the zones the hue is between their hues, so the whole tree is one gradient
    uint16_t sum = 0;
    float hue = 0;
    uint8_t light = 0;
    for (uint8_t n = 0; n < ZONES; n++) {
      sum += lights[n];
      hue += hues[n] * lights[n];
      light = max(light, lights[n]);
    }
    if (sum == 0) {
      leds[i] = CRGB::Black;
      continue;
    }
    hue /= sum;
    leds[i] = colorFromLevels(CHSV(hue, getSaturation(hue), light));
  }
}

/* spectrum */

#define SPECTRUM_RISE_SEC 0.08f
#define SPECTRUM_FALL_SEC 0.45f
#define SPECTRUM_MIN_LIGHT 25
#define SPECTRUM_HUE_TO 195 // violet

static float spectrum[SPECTRUM_BANDS] = {};
static uint32_t spectrumTime = 0;

// Smooth value between the bands. height: 0..1
static float getSpectrumLevel(const float *values, float height) {
  float position = height * (SPECTRUM_BANDS - 1);
  uint8_t n = min((int)position, SPECTRUM_BANDS - 2);
  return values[n] + (values[n + 1] - values[n]) * (position - n);
}

static uint8_t getSpectrumLight(float level) {
  return SPECTRUM_MIN_LIGHT + level * (255 - SPECTRUM_MIN_LIGHT) / 255;
}

void ledSoundSpectrum(SoundLevels levels) {
  float dt = getFrameSec(spectrumTime);
  for (uint8_t n = 0; n < SPECTRUM_BANDS; n++) {
    follow(spectrum[n], levels.spectrum[n], dt, SPECTRUM_RISE_SEC, SPECTRUM_FALL_SEC);
  }

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float height = ledPositions[i].z / 255.0f;
    float hue = height * SPECTRUM_HUE_TO;
    uint8_t light = getSpectrumLight(getSpectrumLevel(spectrum, height));
    leds[i] = colorFromLevels(CHSV(hue, getSaturation(hue), light));
  }
}

/* color spectrum */

// Colors are slower than brightness, or the tree looks nervous
#define HEAT_RISE_SEC 0.15f
#define HEAT_FALL_SEC 0.7f
#define HEAT_HUE 110 // between the colors of a silent and of the loudest band
#define DRIFT_HUE_PER_SEC 4 // for one step of speed when the music is loud

static float heat[SPECTRUM_BANDS] = {};
static float driftHue = 160;
static uint32_t colorSpectrumTime = 0;

void ledSoundColorSpectrum(SoundLevels levels, uint8_t speed) {
  float dt = getFrameSec(colorSpectrumTime);
  float loudness = 0;
  for (uint8_t n = 0; n < SPECTRUM_BANDS; n++) {
    follow(spectrum[n], levels.spectrum[n], dt, SPECTRUM_RISE_SEC, SPECTRUM_FALL_SEC);
    follow(heat[n], levels.spectrum[n], dt, HEAT_RISE_SEC, HEAT_FALL_SEC);
    loudness += heat[n] / 255 / SPECTRUM_BANDS;
  }
  driftHue += speed * DRIFT_HUE_PER_SEC * loudness * dt;
  if (driftHue >= 256) {
    driftHue -= 256;
  }

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float height = ledPositions[i].z / 255.0f;
    uint8_t hue = (uint16_t)(driftHue + getSpectrumLevel(heat, height) * HEAT_HUE / 255); // a circle
    uint8_t light = getSpectrumLight(getSpectrumLevel(spectrum, height));
    leds[i] = colorFromLevels(CHSV(hue, 255, light));
  }
}

/* white */

#define WHITE_RISE_SEC 0.12f
#define WHITE_FALL_SEC 0.45f
#define WHITE_EDGE 60 // leds become bright gradually

static float whiteLevel = 0;
static uint32_t whiteTime = 0;

void ledSoundWhite(SoundLevels levels) {
  float dt = getFrameSec(whiteTime);
  follow(whiteLevel, max(levels.bass, levels.mid), dt, WHITE_RISE_SEC, WHITE_FALL_SEC);

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    // Every led has its own constant threshold, so the bright ones stay in their places
    uint8_t threshold = i * 157;
    float light = constrain((whiteLevel - threshold) / WHITE_EDGE, 0.0f, 1.0f);
    leds[i] = blend(WARM_WHITE_COLOR, WARM_WHITE_BRIGHT_COLOR, (uint8_t)(light * 255));
  }
}
