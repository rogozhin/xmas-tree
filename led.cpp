#define FASTLED_HAS_CLOCKLESS 1 // fix VS Code IntelliSense issue

#include "led.h"
#include "color.h"
#include "rnd.hpp"
#include "matrix.h"
#include "sound.h"
#include "led_sound.h"

CRGB leds[NUM_LEDS];

#define DELAY 1
#define STEP_SIZE 25

#define WARM_WHITE_DARK_COLOR CRGB(0xd4, 0x6a, 0x76) // TODO check color

LedMode ledMode;

uint32_t prevFrame = 0;
bool isSoundFrameShowed = false;

SoundLevels soundLevels;

// Sound is shown at once. Flags and collect are always smooth and use the speed themselves
uint32_t getFrameDelay() {
  uint32_t frame = 1000 / ledMode.fps;
  switch (ledMode.preset) {
    case PRESET_SOUND:
      return 0;
    case PRESET_COLLECT:
    case PRESET_FLAG_WAVE:
    case PRESET_FLAG_SIREN:
      return frame;
    default:
      return frame * (11 - ledMode.speed);
  }
}

uint8_t programStep_test = 0;
void doTestProgram() {
  if (programStep_test >= sizeof(testProgram) / sizeof(testProgram[0])) {
    programStep_test = 0;
  }
  ledCommand command = testProgram[programStep_test];
  doLedCommand(command);
  programStep_test++;
}

void ledsClear() {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  ledsShow();
}

void ledLoopPresetSetup() {
  switch (ledMode.preset) {
    case PRESET_SPARK:
      ledMode.presetColor = ledMode.presetMode == PRESET_MODE_SPARK_WARM || ledMode.presetMode == PRESET_MODE_SPARK_WARM_INVERSE
        ? WARM_WHITE_COLOR
        : CRGB::White;
      if (ledMode.presetMode == PRESET_MODE_SPARK_WARM_INVERSE || ledMode.presetMode == PRESET_MODE_SPARK_WHITE_INVERSE) {
        fill_solid(leds, NUM_LEDS, ledMode.presetColor);
      } else {
        ledsClear();
      }
      break;
    case PRESET_COLLECT:
      ledPresetCollectSetup();
      break;
    case PRESET_RAINBOW:
    case PRESET_SOLID:
    default:
      ledsClear();
      break;
  }
  ledMode.presetInited = true;
}
void ledLoopPreset() {
  if (!ledMode.presetInited) {
    ledLoopPresetSetup();
  }
  switch (ledMode.preset) {
    case PRESET_SOLID:
      fill_solid(leds, NUM_LEDS, ledMode.presetColor);
      break;
    case PRESET_SPARK:
      ledPresetSparkLoop();
      break;
    case PRESET_RAINBOW:
      ledPresetRainbowLoop();
      break;
    case PRESET_COLLECT:
      ledPresetCollectLoop();
      break;
    case PRESET_FLAG_WAVE:
      ledPresetFlagWaveLoop();
      break;
    case PRESET_FLAG_SIREN:
      ledPresetFlagSirenLoop();
      break;
    case PRESET_SOUND:
      ledPresetSoundLoop();
      break;
    default:
      break;
  }
}

bool isLedPresetLoop() {
  uint32_t currentTime = millis();
  if (ledMode.presetStepBig == 0 || !ledMode.shuffle) {
    ledMode.presetStepBig = currentTime;
  }
  if (ledMode.shuffle && ledMode.presetStepBig + BIG_STEP_DELAY < currentTime) {
    ledMode.presetStepBig = currentTime;
    setRandomPreset();
  }
  if (ledMode.preset == PRESET_SOUND && !isSoundFrameShowed) {
    isSoundFrameShowed = true;
    return true;
  }
  if (prevFrame + getFrameDelay() < currentTime) {
    prevFrame = currentTime;
    return true;
  }
  return false;
}
void ledPresetLoop() {
  bool doLoop = isLedPresetLoop();
  if (!doLoop) {
    return;
  }
  #if defined(LED_CORRECTION_MODE) && (LED_CORRECTION_MODE==1)
    for (uint8_t i = 0; i < 50; i++) {
      leds[i] = CRGB::White;
    }
    ledsShow();
    return;
  #endif

  switch (ledMode.mode) {
    case MODE_PRESET:
      ledLoopPreset();
      break;
    default:
      break;
  }
  ledsShow();
}

void ledSetup() {
  colorSetup(ledMode.brightness);
  ledSetMode(MODE_PRESET, DEFAULT_PRESET, DEFAULT_PRESET_MODE);
}

void ledLoop() {
  if (!ledMode.isOn) {
    return;
  }
  if (ledMode.mode == MODE_PRESET) {
    ledPresetLoop();
  }
}

void setLedSoundStatus() {
  if (ledMode.preset == PRESET_SOUND) {
    setSoundStatus(true);
  } else {
    setSoundStatus(false);
  }
}

void ledSetMode(uint8_t newMode) {
  LedPresetElement newPreset = getPresetById(newMode);
  ledMode.mode = newMode;
  ledMode.presetStep = 0;
  ledMode.presetStepSmall = 0;
  ledMode.preset = DEFAULT_PRESET;
  ledMode.presetMode = DEFAULT_PRESET_MODE;
  ledMode.presetInited = false;
  ledMode.fps = newPreset.fps;

  if (ledMode.mode == MODE_CALIBRATION) {
    ledsClear();
  }
  setLedSoundStatus();
}
void ledSetMode(uint8_t newMode, uint8_t newPreset) {
  ledSetMode(newMode);
  ledMode.preset = newPreset;
  setLedSoundStatus();
}
void ledSetMode(uint8_t newMode, uint8_t newPreset, uint8_t newPresetMode) {
  ledSetMode(newMode, newPreset);
  ledMode.presetMode = newPresetMode;
  setLedSoundStatus();
}

void letSetPresetColor() {
  letSetPresetColor(CRGB(palette[random(0, PALETTE_LEN)]));
}
void letSetPresetColor(CRGB newColor) {
  ledMode.presetColor = newColor;
}

void ledOn(int ledNum, CRGB color) {
  leds[ledNum] = color;
  ledsShow();
}
void ledOff(int ledNum) {
  leds[ledNum] = CRGB::Black;
  ledsShow();
};

// Binary calibration frame: LED i is lit when bit `bit` of i is 1 (or 0 when inverse).
// bit == CAL_PARITY_BIT lights by the parity of i, bit < 0 turns everything off.
void ledCalibrationPattern(int8_t bit, bool inverse, CRGB color) {
  if (ledMode.mode != MODE_CALIBRATION) {
    ledSetMode(MODE_CALIBRATION);
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    bool on = false;
    if (bit == CAL_PARITY_BIT) {
      on = __builtin_parity(i);
    } else if (bit >= 0 && bit < 16) {
      on = (i >> bit) & 1;
    }
    if (bit >= 0 && inverse) {
      on = !on;
    }
    leds[i] = on ? color : CRGB::Black;
  }
  ledsShow();
}

bool ledsStatus() {
  return ledMode.isOn;
}
void ledsSwitch() {
  if (ledMode.isOn) {
    ledsOff();
  } else {
    ledsOn();
  }
}
void ledsOn() {
  ledMode.isOn = true;
  setLedSoundStatus();
}
void ledsOff() {
  ledMode.isOn = false;
  ledsClear();
  ledMode.presetInited = false;
  setSoundStatus(false);
}

// Each LED's position comes from led_positions.h (0..255 per axis). Cells are the same
// 8x8x16 grid as before: an LED is in cell x when (pos.x * MATRIX_SIZE) >> 8 == x.
static inline uint8_t cellXY(uint8_t v) {
  return ((uint16_t)v * MATRIX_SIZE) >> 8;
}
static inline uint8_t cellZ(uint8_t v) {
  return ((uint16_t)v * (MATRIX_HEIGHT)) >> 8;
}

void ledSetCell(ledCells cells, CRGB color) {
  if (cells.toX == 255 || cells.toY == 255 || cells.toZ == 255) {
    return;
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    const LedPos &p = ledPositions[i];
    uint8_t x = cellXY(p.x);
    uint8_t y = cellXY(p.y);
    uint8_t z = cellZ(p.z);
    if (x >= cells.fromX && x <= cells.toX && y >= cells.fromY && y <= cells.toY &&
        z >= cells.fromZ && z <= cells.toZ) {
      leds[i] = color;
    }
  }
}
void ledSetCell(uint8_t fromAngle, uint8_t toAngle, uint8_t fromZ, uint8_t toZ, CRGB color) {
  if (toZ == 255) {
    return;
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    const LedPos &p = ledPositions[i];
    uint8_t z = cellZ(p.z);
    if (p.angle >= fromAngle && p.angle <= toAngle && z >= fromZ && z <= toZ) {
      leds[i] = color;
    }
  }
}
void ledSetCell(uint8_t fromAngle, uint8_t toAngle, CRGB color) {
  ledSetCell(fromAngle, toAngle, 0, MATRIX_HEIGHT - 1, color);
}

CRGB decodeColorFromCommand(uint16_t color) {
  uint8_t r = ((color & CMD_R) >> 12) | ((color & CMD_R) >> 8);
  uint8_t g = ((color & CMD_G) >> 8) | ((color & CMD_G) >> 4);
  uint8_t b = (color & CMD_B) | ((color & CMD_B) << 4);

  return CRGB(r, g, b);
}

void doLedCommand(ledCommand command) {
  uint8_t fromX = (command.x & CMD_FROM_X) >> 4;
  uint8_t toX = command.x & CMD_TO_X;
  uint8_t fromY = (command.y & CMD_FROM_Y) >> 4;
  uint8_t toY = command.y & CMD_TO_Y;
  uint8_t fromZ = (command.z & CMD_FROM_Z) >> 4;
  uint8_t toZ = command.z & CMD_TO_Z;
  bool show = (command.x & CMD_SHOW) == CMD_SHOW;
  CRGB color = decodeColorFromCommand(command.color);

  ledSetCell({fromX, fromY, fromZ, toX, toY, toZ}, color);

  if (show) {
    ledsShow();
  }
}

void setSpeed(char speed) {
  if (speed == '+') {
    ledMode.speed += 1;
    if (ledMode.speed > 10) {
      ledMode.speed = 10;
    }
  } else if (speed == '-') {
    ledMode.speed -= 1;
    if (ledMode.speed < 1) {
      ledMode.speed = 1;
    }
  } else {
    if (speed >= '0' && speed <= '9') {
      ledMode.speed = speed - '0' + 1;
    }
  }
}

void setBrightness(char brightness) {
  if (brightness == '+') {
    if (ledMode.brightness + BRIGHTNESS_STEP >= 255) {
      ledMode.brightness = 255;
    } else {
      ledMode.brightness += BRIGHTNESS_STEP;
    }
  } else if (brightness == '-') {
    if (ledMode.brightness - BRIGHTNESS_STEP <= BRIGHTNESS_MIN) {
      ledMode.brightness = BRIGHTNESS_MIN;
    } else {
      ledMode.brightness -= BRIGHTNESS_STEP;
    }
  } else {
    if (brightness >= '0' && brightness <= '9') {
      ledMode.brightness = (brightness - '0' + 1) * BRIGHTNESS_MIN;
    }
  }
  colorSetBrightness(ledMode.brightness);
}

CRGB getRandomPaletteColor(uint16_t seed) {
  return CRGB(palette[getRandomNumber(seed, PALETTE_LEN)]);
}

void incPresetStep(uint16_t limit) {
  ledMode.presetStep++;
  if (ledMode.presetStep >= limit) {
    ledMode.presetStep = 0;
  }
}

LedMode ledGetMode() {
  return ledMode;
}

LedPresetElement getPresetById(uint8_t presetId) {
  if (presetId == 0xFF) {
    return ledPresetList[LED_PRESETS_LEN - 1];
  }
  if (presetId > LED_PRESETS_LEN) {
    return ledPresetList[0];
  }
  for (uint8_t i = 0; i < LED_PRESETS_LEN; i++) {
    if (ledPresetList[i].id == presetId) {
      return ledPresetList[i];
    }
  }
  return ledPresetList[0];
}
void nextPreset() {
  LedPresetElement nextPreset = getPresetById(ledMode.preset + 1);
  ledSetMode(MODE_PRESET, nextPreset.id, nextPreset.defaultMode);
}
void prevPreset() {
  LedPresetElement nextPreset = getPresetById(ledMode.preset - 1);
  ledSetMode(MODE_PRESET, nextPreset.id, nextPreset.defaultMode);
}
void nextPresetMode() {
  if (ledMode.preset == PRESET_SOLID) {
    letSetPresetColor();
    return;
  }
  uint8_t presetId = ledMode.preset;
  uint8_t presetMode = ledMode.presetMode;
  if (presetMode == 0) {
    return;
  }
  LedPresetElement preset = getPresetById(presetId);
  presetMode++;
  if (presetMode > preset.modeLen) {
    presetMode = 1;
  }
  ledSetMode(MODE_PRESET, presetId, presetMode);
}
void setRandomPreset() {
  uint8_t presetNum = random(0, LED_PRESETS_LEN);
  uint8_t presetMode = ledPresetList[presetNum].modeLen > 1 ? random(1, ledPresetList[presetNum].modeLen + 1) : 0;
  ledSetMode(MODE_PRESET, ledPresetList[presetNum].id, presetMode);
}

void showShuffleSymbol() {
  showSymbol(ledMode.shuffle ? MATRIX_SYMBOL_SHUFFLE : MATRIX_SYMBOL_REPEAT, 1000);
}
void setShuffleMode(bool shuffle) {
  bool prevShuffle = ledMode.shuffle;
  ledMode.shuffle = shuffle;
  if (prevShuffle != ledMode.shuffle) {
    showShuffleSymbol();
  }
}
void setShuffleMode() {
  ledMode.shuffle = !ledMode.shuffle;
  showShuffleSymbol();
}
void setSoundLevels(SoundLevels levels) {
  soundLevels = levels;
  isSoundFrameShowed = false;
}

// presets

#define P_SPARK_SPARKS 50
#define P_SPARK_FADE 8
#define P_SPARK_STEPS 500
CRGB getSparkColor(uint16_t dotStep) {
  if (ledMode.presetMode == PRESET_MODE_SPARK_COLOR) {
    return getRandomPaletteColor(dotStep);
  }
  return ledMode.presetColor;
}
void ledPresetSparkLoop() {
  for (uint8_t s = 0; s < P_SPARK_SPARKS; s++) {
    uint16_t dotStep = ledMode.presetStep * P_SPARK_SPARKS + s;
    uint16_t spark = getRandomNumber(dotStep, NUM_LEDS);
    CRGB color = getSparkColor(dotStep);
    leds[spark] = color;
    for (int16_t i = ledMode.presetStep - 1; i >= 0 && i + P_SPARK_FADE > ledMode.presetStep; i--) {
      dotStep = i * P_SPARK_SPARKS + s;
      spark = getRandomNumber(dotStep, NUM_LEDS);
      uint16_t fade = ledMode.presetMode == PRESET_MODE_SPARK_WARM_INVERSE || ledMode.presetMode == PRESET_MODE_SPARK_WHITE_INVERSE
        ? (P_SPARK_FADE - (ledMode.presetStep - i)) / 3
        : ledMode.presetStep - i;
      color = getSparkColor(dotStep);
      color = fadeColor(color, fade, P_SPARK_FADE);
      leds[spark] = color;
    }
  }
  incPresetStep(P_SPARK_STEPS);
}

#define P_RAINBOW_HUE_STEP 5
#define P_RAINBOW_STEPS 255 / P_RAINBOW_HUE_STEP
void ledPresetRainbowLoop() {
  fill_rainbow_circular(leds, NUM_LEDS, ledMode.presetStep * P_RAINBOW_HUE_STEP, 0);
  // FastLED makes the rainbow for a strip without gamma
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    leds[i] = colorFromLevels(leds[i]);
  }

  incPresetStep(P_RAINBOW_STEPS);
}

// How many frame delays of the current speed have passed. Presets that move by time are smooth
float getPassedSteps(uint32_t &prevTime) {
  uint32_t currentTime = millis();
  uint32_t passed = min(currentTime - prevTime, (uint32_t)100); // do not jump after a pause
  prevTime = currentTime;
  return (float)passed / (1000 / FPS * (11 - ledMode.speed));
}

// Heights are in rows, a layer is one row high and falls one row for a step
#define P_COLLECT_EDGE 0.8f // soft edge below the layer
#define P_COLLECT_TRAIL 0.4f // how much of the trail is left after every step
float collectHeight = 0; // the bottom of the falling layer, ledMode.presetStep is the top of the collected ones
uint32_t collectTime = 0;

void collectNextLayer() {
  collectHeight = MATRIX_HEIGHT;
  if (ledMode.presetMode == PRESET_MODE_COLLECT_FULL && ledMode.presetStep != 0) {
    return; // one color for the whole tree
  }
  CRGB prevColor = ledMode.presetColor;
  uint16_t seed = millis();
  do {
    ledMode.presetColor = getRandomPaletteColor(seed++);
  } while (ledMode.presetColor == prevColor);
}

void ledPresetCollectSetup() {
  ledsClear();
  ledMode.presetStep = 0;
  collectNextLayer();
}

// The layer has moved to collectHeight from prevHeight
void collectDrawLayer(float prevHeight) {
  bool isLanded = collectHeight <= ledMode.presetStep;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float height = ledPositions[i].z * (MATRIX_HEIGHT) / 256.0f;
    if (height < ledMode.presetStep || height >= prevHeight + 1) {
      continue;
    }
    float below = collectHeight - height;
    if (below <= 0) {
      leds[i] = ledMode.presetColor;
    } else if (below < P_COLLECT_EDGE && !isLanded) {
      leds[i] = blend(leds[i], ledMode.presetColor, (uint8_t)(255 * (1 - below / P_COLLECT_EDGE)));
    }
  }
}

// Layers fall from the top and collect at the bottom. When the tree is full, the next layer goes
// through the old ones and everything starts again
void ledPresetCollectLoop() {
  float steps = getPassedSteps(collectTime);

  if (ledMode.presetMode == PRESET_MODE_COLLECT_CLEAR || ledMode.presetMode == PRESET_MODE_COLLECT_FULL) {
    uint8_t trail = 255 * powf(P_COLLECT_TRAIL, steps);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float height = ledPositions[i].z * (MATRIX_HEIGHT) / 256.0f;
      // After the first layer there is nothing but trails above the collected ones
      if (height >= ledMode.presetStep && (ledMode.presetStep > 0 || height >= collectHeight + 1)) {
        leds[i].nscale8(trail);
      }
    }
  }

  while (steps > 0) {
    float prevHeight = collectHeight;
    collectHeight = max((float)ledMode.presetStep, collectHeight - steps);
    steps -= prevHeight - collectHeight;
    collectDrawLayer(prevHeight);
    if (collectHeight > ledMode.presetStep) {
      break;
    }
    incPresetStep(MATRIX_HEIGHT);
    collectNextLayer();
  }
}

struct FlagStrip {
  CRGB color;
  uint8_t height;
};
static FlagStrip flagBL[] = {{CRGB::White, 7}, {CRGB::Red, 5}, {CRGB::White, 4}};
static FlagStrip flagNL[] = {{CRGB::Red, 6}, {CRGB::White, 6}, {CRGB::Blue, 4}};
static FlagStrip flagUA[] = {{CRGB::Blue, 10}, {0xFFD400, 6}};
static FlagStrip flagSP[] = {{CRGB::Red, 7}, {0xFFD400, 5}, {CRGB::Red, 4}};
FlagStrip *getCurrentFlag() {
  if (ledMode.presetMode == PRESET_MODE_FLAG_BL) {
    return flagBL;
  }
  if (ledMode.presetMode == PRESET_MODE_FLAG_NL) {
    return flagNL;
  }
  if (ledMode.presetMode == PRESET_MODE_FLAG_UA) {
    return flagUA;
  }
  if (ledMode.presetMode == PRESET_MODE_FLAG_SP) {
    return flagSP;
  }
}
uint8_t getCurrentFlagLen() {
  if (ledMode.presetMode == PRESET_MODE_FLAG_BL) {
    return sizeof(flagBL) / sizeof(flagBL[0]);
  }
  if (ledMode.presetMode == PRESET_MODE_FLAG_NL) {
    return sizeof(flagNL) / sizeof(flagNL[0]);
  }
  if (ledMode.presetMode == PRESET_MODE_FLAG_UA) {
    return sizeof(flagUA) / sizeof(flagUA[0]);
  }
  if (ledMode.presetMode == PRESET_MODE_FLAG_SP) {
    return sizeof(flagSP) / sizeof(flagSP[0]);
  }
}

// In LedPos.z units, 256 is the whole tree
#define P_FLAG_WAVE_HEIGHT 20
#define P_FLAG_WAVE_RIPPLE_HEIGHT 8 // the second wave, makes the first one less regular
#define P_FLAG_WAVE_DRIFT_HEIGHT 9 // the whole flag slowly goes up and down
#define P_FLAG_WAVE_EDGE 14 // soft border between the colors
#define P_FLAG_WAVE_SHADOW 100 // how dark the folds are, 0..255
// Steps for the whole period
#define P_FLAG_WAVE_STEPS 25
#define P_FLAG_WAVE_RIPPLE_STEPS 37
#define P_FLAG_WAVE_DRIFT_STEPS 90
// Phases are circles, 65536 is the whole one
uint16_t flagWavePhase = 0;
uint16_t flagRipplePhase = 0;
uint16_t flagDriftPhase = 0;
uint32_t flagWaveTime = 0;

// Horizontal strips like on a real flag. Waves go around the tree, bend the borders between the
// colors and carry light and dark folds
void ledPresetFlagWaveLoop() {
  FlagStrip *flag = getCurrentFlag();
  uint8_t flagLen = getCurrentFlagLen();

  float steps = getPassedSteps(flagWaveTime);
  flagWavePhase += (uint16_t)(steps * 65536 / P_FLAG_WAVE_STEPS);
  flagRipplePhase += (uint16_t)(steps * 65536 / P_FLAG_WAVE_RIPPLE_STEPS);
  flagDriftPhase += (uint16_t)(steps * 65536 / P_FLAG_WAVE_DRIFT_STEPS);
  float drift = sin16(flagDriftPhase) / 32768.0f * P_FLAG_WAVE_DRIFT_HEIGHT;

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    const LedPos &p = ledPositions[i];
    // A whole number of waves around the tree, so there is no seam. Height makes the folds diagonal
    uint16_t wavePhase = p.angle * 256 * 2 + p.z * 100 - flagWavePhase;
    uint16_t ripplePhase = p.angle * 256 * 3 + flagRipplePhase;
    float shift = drift
      + sin16(wavePhase) / 32768.0f * P_FLAG_WAVE_HEIGHT
      + sin16(ripplePhase) / 32768.0f * P_FLAG_WAVE_RIPPLE_HEIGHT;

    float fromTop = 255 - p.z + shift;
    CRGB color = flag[0].color;
    int16_t border = 0;
    for (uint8_t n = 1; n < flagLen; n++) {
      border += flag[n - 1].height * (256 / (MATRIX_HEIGHT)); // the macro has no parentheses
      float part = constrain((fromTop - border) / P_FLAG_WAVE_EDGE + 0.5f, 0.0f, 1.0f);
      color = blend(color, flag[n].color, (uint8_t)(part * 255));
    }
    uint8_t shadow = (32768 - cos16(wavePhase)) * P_FLAG_WAVE_SHADOW >> 16;
    leds[i] = color.nscale8_video(255 - shadow);
  }
}

#define P_FLAG_SIREN_STEP_ANGLE 8 // for one frame delay of the current speed
#define P_FLAG_SIREN_EDGE 48 // soft edge between the strips, 256 is the whole strip
float flagSirenAngle = 0;
uint32_t flagSirenTime = 0;

// Vertical strips that spin around the tree. The flag is drawn twice, so it is seen from any side
void ledPresetFlagSirenLoop() {
  FlagStrip *flag = getCurrentFlag();
  uint8_t flagLen = getCurrentFlagLen();

  flagSirenAngle += P_FLAG_SIREN_STEP_ANGLE * getPassedSteps(flagSirenTime);
  if (flagSirenAngle >= 256) {
    flagSirenAngle -= 256;
  }

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    // Both values are circles, so there is no seam
    uint8_t angle = ledPositions[i].angle - (uint8_t)flagSirenAngle;
    uint8_t flagPosition = angle * 2;

    uint16_t stripPosition = flagPosition * flagLen;
    uint8_t stripN = stripPosition >> 8;
    int16_t edge = (stripPosition & 0xFF) - (256 - P_FLAG_SIREN_EDGE);
    leds[i] = flag[stripN].color;
    if (edge > 0) {
      leds[i] = blend(leds[i], flag[(stripN + 1) % flagLen].color, (uint8_t)(edge * 255 / P_FLAG_SIREN_EDGE));
    }
  }
}

uint8_t prevR = 0;
uint8_t prevG = 0;
uint8_t prevB = 0;
void setPrevSoundLevels(uint8_t fadeStep, uint8_t minFade) {
  if (prevR < soundLevels.bass) {
    prevR = soundLevels.bass;
  } else if (prevR > fadeStep + minFade) {
    prevR -= fadeStep;
  } else {
    prevR = minFade;
  }
  if (prevG < soundLevels.mid) {
    prevG = soundLevels.mid;
  } else if (prevG > fadeStep + minFade) {
    prevG -= fadeStep;
  } else {
    prevG = minFade;
  }
  if (prevB < soundLevels.treble) {
    prevB = soundLevels.treble;
  } else if (prevB > fadeStep + minFade) {
    prevB -= fadeStep;
  } else {
    prevB = minFade;
  }
}
#define SOUND_ROUND_START_ANGLE 0
#define SOUND_ROUND_FADE 20
#define SOUND_ROUND_MIN_FADE 5
void ledPresetSoundLoopRound() {
  setPrevSoundLevels(SOUND_ROUND_FADE, SOUND_ROUND_MIN_FADE);
  CRGB wwB = WARM_WHITE_BRIGHT_COLOR;
  CRGB wwD = WARM_WHITE_DARK_COLOR;
  uint8_t level = (prevR + prevG + prevB) / 3.0;
  CRGB baseColor = CRGB(
    min(255, wwB.red + (wwB.red - wwD.red) * level / 255),
    min(255, wwB.green + (wwB.green - wwD.green) * level / 255),
    min(255, wwB.blue + (wwB.blue - wwD.blue) * level / 255)
  );
  fill_solid(leds, NUM_LEDS, baseColor);
  ledSetCell(SOUND_ROUND_START_ANGLE, prevB, CRGB::Blue);
  ledSetCell(255 - SOUND_ROUND_START_ANGLE - prevR, 255 - SOUND_ROUND_START_ANGLE, CRGB::Red);
}

#define SOUND_EQ_FADE 10
#define SOUND_EQ_MIN_FADE 5
void ledPresetSoundLoopEq() {
  setPrevSoundLevels(SOUND_EQ_FADE, SOUND_EQ_MIN_FADE);
  uint8_t level = ((prevR + prevG + prevB) / 3) >> 4;
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  ledSetCell({0, 0, 0, MATRIX_SIZE, MATRIX_SIZE, level}, colorFromLevels(CRGB(prevR, prevB, prevG)));
}

void ledPresetSoundLoop() {
  switch (ledMode.presetMode) {
    case PRESET_MODE_SOUND_COLOR_ZONES:
      ledSoundColorZones(soundLevels);
      break;
    case PRESET_MODE_SOUND_SPECTRUM:
      ledSoundSpectrum(soundLevels);
      break;
    case PRESET_MODE_SOUND_COLOR_SPECTRUM:
      ledSoundColorSpectrum(soundLevels, ledMode.speed);
      break;
    case PRESET_MODE_SOUND_WHITE:
      ledSoundWhite(soundLevels);
      break;
    case PRESET_MODE_SOUND_EQ:
      ledPresetSoundLoopEq();
      break;
    case PRESET_MODE_SOUND_ROUND:
      ledPresetSoundLoopRound();
      break;
    default:
      break;
  }
}
