#include <Arduino.h>
#include "bench.h"
#include "led.h"
#include "color.h"

// From led.cpp
extern CRGB leds[NUM_LEDS];
void ledSetCell(uint8_t fromAngle, uint8_t toAngle, CRGB color);

#define BENCH_ITER 200

/* timing: DWT cycle counter for the LED code; show() is timed with micros() below */

static bool useCycles = false;

static void timerInit() {
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  useCycles = !(DWT->CTRL & DWT_CTRL_NOCYCCNT_Msk);
  if (useCycles) {
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  }
}
static inline uint32_t timerNow() {
  return useCycles ? DWT->CYCCNT : micros();
}
static float timerToUs(uint32_t ticks) {
  return useCycles ? ticks / (SystemCoreClock / 1000000.0f) : (float)ticks;
}

/* effects only possible with fine coordinates */

// soft horizontal plane at any height (0..255), not just 16 steps
static void coordSmoothPlane(uint8_t level, CRGB color) {
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t d = abs((int16_t)ledPositions[i].z - level);
    uint8_t v = d >= 32 ? 0 : 255 - d * 8;
    leds[i] = color;
    leds[i].nscale8_video(v);
  }
}

// rotating rainbow spiral: hue from angle + height + time, HSV -> RGB per LED
static void coordSpiral(uint8_t t) {
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    leds[i] = CHSV(ledPositions[i].angle + ledPositions[i].z + t, 255, 255);
  }
}

// the naive way: float trig per LED per frame (what to avoid)
static void coordFloatNaive(float t) {
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = ledPositions[i].x - 127.5f;
    float y = ledPositions[i].y - 127.5f;
    float a = atan2f(y, x);
    float r = sqrtf(x * x + y * y);
    uint8_t v = (uint8_t)(127.5f + 127.5f * sinf(a * 3 + r * 0.05f + t));
    leds[i] = CRGB(v, 0, 255 - v);
  }
}

/* runner */

static void clearLeds() {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
}

static void printRow(const char *name, float value, const char *unit = "us") {
  Serial.print("  ");
  Serial.print(name);
  for (int pad = strlen(name); pad < 38; pad++) {
    Serial.print(' ');
  }
  Serial.print(value, 1);
  Serial.print(' ');
  Serial.println(unit);
}

struct BenchCase {
  const char *name;
  ledCells cells;  // used when isAngle is false
  bool isAngle;
  uint8_t fromAngle, toAngle;
};

static const BenchCase cases[] = {
  {"whole tree", {0, 0, 0, MATRIX_SIZE - 1, MATRIX_SIZE - 1, MATRIX_HEIGHT - 1}, false, 0, 0},
  {"one layer (as presets call it)", {0, 0, 5, MATRIX_SIZE, MATRIX_SIZE, 5}, false, 0, 0},
  {"bottom 8 layers (sound preset)", {0, 0, 0, MATRIX_SIZE, MATRIX_SIZE, 7}, false, 0, 0},
  {"single cell", {3, 3, 5, 3, 3, 5}, false, 0, 0},
  {"angle sector 0..63", {0, 0, 0, 0, 0, 0}, true, 0, 63},
};
#define CASES_LEN (sizeof(cases) / sizeof(cases[0]))

static void runCase(const BenchCase &c) {
  CRGB color = CRGB(0x40, 0x80, 0xC0);
  if (c.isAngle) {
    ledSetCell(c.fromAngle, c.toAngle, color);
  } else {
    ledSetCell(c.cells, color);
  }
}

static float timeCase(const BenchCase &c) {
  uint32_t start = timerNow();
  for (uint16_t n = 0; n < BENCH_ITER; n++) {
    runCase(c);
  }
  return timerToUs(timerNow() - start) / BENCH_ITER;
}

void benchRun() {
  timerInit();

  Serial.println();
  Serial.println("=== LED benchmark ===");
  Serial.print("CPU clock: ");
  Serial.print(SystemCoreClock / 1000000);
  Serial.print(" MHz, timer: ");
  Serial.println(useCycles ? "DWT cycles" : "micros()");
  Serial.print("LEDs: ");
  Serial.println(NUM_LEDS);

  Serial.println();
  Serial.println("ledSetCell (per-LED coordinates):");
  float wholeTree = 0;
  for (uint8_t k = 0; k < CASES_LEN; k++) {
    float us = timeCase(cases[k]);
    if (k == 0) {
      wholeTree = us;
    }
    printRow(cases[k].name, us);
  }

  Serial.println("Effects with fine coordinates:");
  uint32_t start = timerNow();
  for (uint16_t n = 0; n < BENCH_ITER; n++) {
    coordSmoothPlane(n, CRGB::White);
  }
  printRow("smooth plane (integer)", timerToUs(timerNow() - start) / BENCH_ITER);

  start = timerNow();
  for (uint16_t n = 0; n < BENCH_ITER; n++) {
    coordSpiral(n);
  }
  float spiral = timerToUs(timerNow() - start) / BENCH_ITER;
  printRow("rainbow spiral (CHSV per LED)", spiral);

  start = timerNow();
  for (uint16_t n = 0; n < BENCH_ITER; n++) {
    coordFloatNaive(n * 0.05f);
  }
  float naive = timerToUs(timerNow() - start) / BENCH_ITER;
  printRow("float atan2/sqrt/sin per LED", naive);

  // FastLED's Renesas driver resets the DWT cycle counter inside show(),
  // so time it with micros() instead (the driver re-enables interrupts between LEDs).
  clearLeds();
  const uint8_t showIter = 20;
  uint32_t showStart = micros();
  for (uint8_t n = 0; n < showIter; n++) {
    ledsShow();
  }
  float show = (float)(micros() - showStart) / showIter;
  Serial.println("Strip output:");
  printRow("ledsShow()", show);

  Serial.println();
  Serial.println("Max FPS (show + one call, nothing else):");
  printRow("whole tree", 1000000.0f / (show + wholeTree), "fps");
  printRow("rainbow spiral", 1000000.0f / (show + spiral), "fps");
  printRow("float naive", 1000000.0f / (show + naive), "fps");
  Serial.println("=== end ===");
  Serial.println();

  clearLeds();
  ledsShow();
}
