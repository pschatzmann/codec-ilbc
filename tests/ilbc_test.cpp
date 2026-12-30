/**
 * Tests for the C++ API in iLBC.h: returns a non zero exit code on failure
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include "iLBC.h"

static int failures = 0;

#define CHECK(cond)                                                  \
  do {                                                               \
    if (!(cond)) {                                                   \
      printf("  FAILED line %d: %s\n", __LINE__, #cond);             \
      failures++;                                                    \
    }                                                                \
  } while (0)

static const int FRAMES = 50;

/// Voice like test signal: harmonics of 200 Hz with a slowly changing volume
static std::vector<int16_t> testSignal(int len) {
  const double PI_D = 3.14159265358979323846;
  std::vector<int16_t> result(len);
  for (int i = 0; i < len; i++) {
    double t = i / 8000.0;
    double envelope = 0.6 + 0.4 * sin(2 * PI_D * 3 * t);
    double value = sin(2 * PI_D * 200 * t) + 0.5 * sin(2 * PI_D * 400 * t) +
                   0.25 * sin(2 * PI_D * 600 * t);
    result[i] = static_cast<int16_t>(6000 * envelope * value);
  }
  return result;
}

/// Best normalized correlation over the possible codec delays. The unmodified
/// RFC 3951 code reaches about 0.82 with the test signal
static double similarity(const std::vector<int16_t> &in,
                         const std::vector<int16_t> &out) {
  double best = 0;
  for (size_t lag = 0; lag <= 160; lag++) {
    double xy = 0, xx = 0, yy = 0;
    // skip the start while the codec state is settling
    for (size_t i = 480; i + lag < out.size(); i++) {
      xy += (double)in[i] * out[i + lag];
      xx += (double)in[i] * in[i];
      yy += (double)out[i + lag] * out[i + lag];
    }
    if (xx > 0 && yy > 0) best = std::max(best, xy / sqrt(xx * yy));
  }
  return best;
}

static double energy(const std::vector<int16_t> &data) {
  double sum = 0;
  for (int16_t v : data) sum += (double)v * v;
  return sum / data.size();
}

static void testSizes(EnumLBCFrameSize size, int samples, int bytes) {
  iLBCEncode encoder(size);
  iLBCDecode decoder(size);
  CHECK(encoder.getSamples() == samples);
  CHECK(encoder.getEncodedBytes() == bytes);
  CHECK(decoder.getSamples() == samples);
  CHECK(decoder.getEncodedBytes() == bytes);

  std::vector<int16_t> pcm(samples, 0);
  std::vector<uint8_t> data(bytes);
  CHECK(encoder.encode(pcm.data(), data.data()) == bytes);
  CHECK(decoder.decode(data.data(), pcm.data()) ==
        samples * (int)sizeof(int16_t));
}

static void testRoundTrip(EnumLBCFrameSize size, bool enhancer) {
  iLBCEncode encoder(size);
  iLBCDecode decoder(size, enhancer);
  int samples = encoder.getSamples();
  std::vector<int16_t> in = testSignal(samples * FRAMES);
  std::vector<int16_t> out(in.size());
  std::vector<uint8_t> data(encoder.getEncodedBytes());

  for (int f = 0; f < FRAMES; f++) {
    encoder.encode(&in[f * samples], data.data());
    decoder.decode(data.data(), &out[f * samples]);
  }
  double result = similarity(in, out);
  printf("  %d ms, enhancer %d: similarity %.3f\n", (int)size, enhancer, result);
  CHECK(result > 0.8);
}

static void testSilence(EnumLBCFrameSize size) {
  iLBCEncode encoder(size);
  iLBCDecode decoder(size);
  std::vector<int16_t> in(encoder.getSamples(), 0), out(in.size());
  std::vector<uint8_t> data(encoder.getEncodedBytes());
  for (int f = 0; f < FRAMES; f++) {
    encoder.encode(in.data(), data.data());
    decoder.decode(data.data(), out.data());
    CHECK(energy(out) < 100);
  }
}

/// The float API must give the same result as the int16_t API
static void testFloatApi(EnumLBCFrameSize size) {
  iLBCEncode encInt(size), encFloat(size);
  iLBCDecode decInt(size), decFloat(size);
  int samples = encInt.getSamples();
  int bytes = encInt.getEncodedBytes();
  std::vector<int16_t> in = testSignal(samples * FRAMES), out(samples);
  std::vector<float> inF(samples), outF(samples);
  std::vector<uint8_t> data(bytes), dataF(bytes);

  for (int f = 0; f < FRAMES; f++) {
    std::copy_n(&in[f * samples], samples, inF.begin());
    encInt.encode(&in[f * samples], data.data());
    CHECK(encFloat.encode(inF.data(), dataF.data()) == bytes);
    CHECK(data == dataF);
    decInt.decode(data.data(), out.data());
    CHECK(decFloat.decode(dataF.data(), outF.data()) ==
          samples * (int)sizeof(float));
    for (int i = 0; i < samples; i++) {
      float clipped = std::min(std::max(outF[i], (float)MIN_SAMPLE),
                               (float)MAX_SAMPLE);
      CHECK(out[i] == static_cast<int16_t>(clipped));
    }
  }
}

/// Lost frames must be concealed with a signal which is fading, not growing
static void testPacketLoss(EnumLBCFrameSize size) {
  iLBCEncode encoder(size);
  iLBCDecode decoder(size);
  int samples = encoder.getSamples();
  std::vector<int16_t> in = testSignal(samples * FRAMES), out(samples);
  std::vector<uint8_t> data(encoder.getEncodedBytes());

  for (int f = 0; f < 10; f++) {
    encoder.encode(&in[f * samples], data.data());
    decoder.decode(data.data(), out.data());
  }
  double before = energy(out);

  decoder.decode(data.data(), out.data(), MODE_BAD);
  CHECK(energy(out) > 0.1 * before);  // concealed, not muted
  for (int f = 0; f < 20; f++) {
    decoder.decode(data.data(), out.data(), MODE_BAD);
  }
  CHECK(energy(out) < before);

  // decoding recovers with the next good frames
  for (int f = 10; f < 20; f++) {
    encoder.encode(&in[f * samples], data.data());
    decoder.decode(data.data(), out.data());
  }
  CHECK(energy(out) > 0.1 * before);
}

int main() {
  testSizes(ms20, 160, 38);
  testSizes(ms30, 240, 50);
  for (EnumLBCFrameSize size : {ms20, ms30}) {
    testRoundTrip(size, true);
    testRoundTrip(size, false);
    testSilence(size);
    testFloatApi(size);
    testPacketLoss(size);
  }
  printf("%s (%d failures)\n", failures == 0 ? "PASSED" : "FAILED", failures);
  return failures == 0 ? 0 : 1;
}
