#include "sound.h"

#include <arduinoFFT.h>

#define MIC_PIN A0

#define SAMPLES 256 // Must be a power of 2
#define SAMPLING_FREQUENCY 10000 // Hz
#define SAMPLING_PERIOD_US (1000000 / SAMPLING_FREQUENCY)

#define BAND_BASS 0
#define BAND_MID 1
#define BAND_TREBLE 2
#define BANDS 3

// The first FFT bin after each band. One bin is 39 Hz, bin 0 (constant voltage) is skipped
static const uint8_t bandEnd[BANDS] = {5, 52, SAMPLES / 2}; // 175 Hz, 2 kHz, 5 kHz

// Pitches (in bins) that are the ends of the color range of a band. Narrower than the band: there is
// almost no music near the upper ends
static const float pitchFrom[BANDS] = {1.2f, 5, 55};
static const float pitchTo[BANDS] = {3.5f, 28, 100};

static const uint8_t spectrumEnd[SPECTRUM_BANDS] = {2, 3, 4, 6, 9, 13, 19, 28, 41, 60, 88, SAMPLES / 2};
#define SPECTRUM_MIN_SPAN 2.5f
#define SPECTRUM_MIN_PART 0.12f // a band much weaker than the loudest one stays dim

// The room is measured in ADC units: the quietest and the loudest recent sound of every band
#define FLOOR_RISE_SEC 20.0f
#define PEAK_FALL_SEC 5.0f
// The smallest distance between them, so that noise in a silent room is not stretched to a full
// scale. Raise it if the tree reacts to silence, lower it if quiet music is not visible
static const float minSpan[BANDS] = {6, 6, 3};

struct Band {
  float floor;
  float peak;
};

static bool isSoundOn = false;
static bool isRoomMeasured = false;
static Band bands[BANDS];
static Band spectrumBands[SPECTRUM_BANDS];
static uint32_t lastCompute = 0;

static void (*getSoundHandler)(SoundLevels levels);

static float vReal[SAMPLES];
static float vImag[SAMPLES];
static float window[SAMPLES / 2]; // the second half is a mirror
static ArduinoFFT<float> FFT = ArduinoFFT<float>(vReal, vImag, SAMPLES, SAMPLING_FREQUENCY);

static void sample() {
  uint32_t next = micros();
  for (uint16_t i = 0; i < SAMPLES; i++) {
    vReal[i] = analogRead(MIC_PIN);
    vImag[i] = 0;
    next += SAMPLING_PERIOD_US;
    while ((int32_t)(micros() - next) < 0);
  }
}

// Replaces vReal with the energy of every bin
static void measureBins() {
  float mean = 0;
  for (uint16_t i = 0; i < SAMPLES; i++) {
    mean += vReal[i];
  }
  mean /= SAMPLES;
  for (uint16_t i = 0; i < SAMPLES; i++) {
    vReal[i] = (vReal[i] - mean) * window[i < SAMPLES / 2 ? i : SAMPLES - 1 - i];
  }
  FFT.compute(FFTDirection::Forward);
  for (uint16_t bin = 1; bin < SAMPLES / 2; bin++) {
    vReal[bin] = vReal[bin] * vReal[bin] + vImag[bin] * vImag[bin];
  }
}

// Loudness of every band in ADC units
static void measureBands(const uint8_t *ends, uint8_t count, float *loudness) {
  uint8_t bin = 1;
  for (uint8_t band = 0; band < count; band++) {
    float energy = 0;
    for (; bin < ends[band]; bin++) {
      energy += vReal[bin];
    }
    loudness[band] = sqrtf(energy) * 4 / SAMPLES;
  }
}

// Average pitch, where the strongest bins mean the most. It is more stable than the strongest bin
static uint8_t getPitch(uint8_t band) {
  float sum = 0;
  float weights = 0;
  for (uint8_t bin = band == 0 ? 1 : bandEnd[band - 1]; bin < bandEnd[band]; bin++) {
    float weight = vReal[bin] * vReal[bin];
    sum += weight * log2f(bin);
    weights += weight;
  }
  if (weights <= 0) {
    return 0;
  }
  float from = log2f(pitchFrom[band]);
  float to = log2f(pitchTo[band]);
  return constrain((sum / weights - from) / (to - from), 0.0f, 1.0f) * 255;
}

static uint8_t getLevel(Band &band, float loudness, float bandMinSpan, float dt) {
  if (loudness < band.floor) {
    band.floor = loudness;
  } else {
    band.floor += (loudness - band.floor) * min(1.0f, dt / FLOOR_RISE_SEC);
  }
  if (loudness > band.peak) {
    band.peak = loudness;
  } else {
    band.peak += (loudness - band.peak) * min(1.0f, dt / PEAK_FALL_SEC);
  }
  float span = max(band.peak - band.floor, bandMinSpan);
  return constrain((loudness - band.floor) / span, 0.0f, 1.0f) * 255;
}

static void compute() {
  uint32_t now = millis();
  float dt = (now - lastCompute) / 1000.0f;
  lastCompute = now;

  float loudness[BANDS];
  float spectrum[SPECTRUM_BANDS];
  measureBins();
  measureBands(bandEnd, BANDS, loudness);
  measureBands(spectrumEnd, SPECTRUM_BANDS, spectrum);

  if (!isRoomMeasured) {
    isRoomMeasured = true;
    for (uint8_t i = 0; i < BANDS; i++) {
      bands[i] = {loudness[i], loudness[i]};
    }
    for (uint8_t i = 0; i < SPECTRUM_BANDS; i++) {
      spectrumBands[i] = {spectrum[i], spectrum[i]};
    }
    dt = 0;
  }

  SoundLevels levels;
  levels.bass = getLevel(bands[BAND_BASS], loudness[BAND_BASS], minSpan[BAND_BASS], dt);
  levels.mid = getLevel(bands[BAND_MID], loudness[BAND_MID], minSpan[BAND_MID], dt);
  levels.treble = getLevel(bands[BAND_TREBLE], loudness[BAND_TREBLE], minSpan[BAND_TREBLE], dt);

  levels.bassPitch = getPitch(BAND_BASS);
  levels.midPitch = getPitch(BAND_MID);
  levels.treblePitch = getPitch(BAND_TREBLE);

  float loudest = 0;
  for (uint8_t i = 0; i < SPECTRUM_BANDS; i++) {
    loudest = max(loudest, spectrumBands[i].peak);
  }
  float spectrumMinSpan = max(SPECTRUM_MIN_SPAN, loudest * SPECTRUM_MIN_PART);
  for (uint8_t i = 0; i < SPECTRUM_BANDS; i++) {
    levels.spectrum[i] = getLevel(spectrumBands[i], spectrum[i], spectrumMinSpan, dt);
  }
  getSoundHandler(levels);
}

void setSoundStatus(bool status) {
  if (status && !isSoundOn) {
    isRoomMeasured = false;
  }
  isSoundOn = status;
}

void soundSetup(void (*getSoundHandlerFunc)(SoundLevels levels)) {
  getSoundHandler = getSoundHandlerFunc;
  for (uint16_t i = 0; i < SAMPLES / 2; i++) { // Hann
    window[i] = 0.5f - 0.5f * cosf(2 * PI * i / (SAMPLES - 1));
  }
  pinMode(MIC_PIN, INPUT);
}

void soundLoop() {
  if (!isSoundOn) {
    return;
  }
  sample();
  compute();
}
