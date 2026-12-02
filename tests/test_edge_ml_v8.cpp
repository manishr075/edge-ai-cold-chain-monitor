#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include "../firmware/ColdChain_EdgeAI_v2/edge_ml_model_v8.h"
#include "../firmware/ColdChain_EdgeAI_v2/nepal_replay_dataset.h"

static void run_replay_trace(const char* label, const NepalLogTagSample* arr, uint16_t n, bool check_heat) {
  float b[5] = {0};
  int cnt = 0, hStreak = 0, fStreak = 0;
  int firstWarnIdx = -1, firstBreachIdx = -1;
  for (uint16_t i = 0; i < n; ++i) {
    float t = arr[i].tempC;
    if (check_heat && t >= 8.0f) { if (firstBreachIdx < 0) firstBreachIdx = i; cnt = 0; hStreak = 0; continue; }
    if (!check_heat && t <= 2.0f) { if (firstBreachIdx < 0) firstBreachIdx = i; cnt = 0; fStreak = 0; continue; }
    if (cnt < 5) b[cnt++] = t;
    else { for (int k = 0; k < 4; ++k) b[k] = b[k+1]; b[4] = t; }
    if (cnt == 5) {
      float mean = (b[0]+b[1]+b[2]+b[3]+b[4]) / 5.0f;
      float var = 0.0f;
      for (int k = 0; k < 5; ++k) { float d = b[k] - mean; var += d*d; }
      float stdv = sqrtf(var / 5.0f);
      float slope = (b[4] - b[0]) / 40.0f;
      float d10 = b[4] - b[3], d20 = b[4] - b[2];
      float accel = slope - d20 / 20.0f;
      float rising = 0.0f, falling = 0.0f, gt6 = 0.0f, lt4 = 0.0f;
      for (int k = 1; k < 5; ++k) { if (b[k] > b[k-1]) rising += 0.25f; if (b[k] < b[k-1]) falling += 0.25f; }
      for (int k = 0; k < 5; ++k) { if (b[k] > 6.0f) gt6 += 1.0f; if (b[k] < 4.0f) lt4 += 1.0f; }
      float hf[10] = {b[4], mean, stdv, slope, d10, d20, rising, 8.0f - b[4], gt6, accel};
      float ff[10] = {b[4], mean, stdv, slope, d10, d20, falling, b[4] - 2.0f, lt4, accel};
      float hs = edge_ml_v8_heat_probability(hf);
      float fs = edge_ml_v8_freeze_probability(ff);
      if (hs >= EDGE_ML_V8_HEAT_THRESHOLD) ++hStreak; else hStreak = 0;
      if (fs >= EDGE_ML_V8_FREEZE_THRESHOLD) ++fStreak; else fStreak = 0;
      if (check_heat && hStreak >= 2 && firstWarnIdx < 0) firstWarnIdx = i;
      if (!check_heat && fStreak >= 2 && firstWarnIdx < 0) firstWarnIdx = i;
    }
  }
  int leadMin = (firstWarnIdx >= 0 && firstBreachIdx >= 0) ? (firstBreachIdx - firstWarnIdx) * 10 : -1;
  printf("[REPLAY %s] first_warn_step=%d (%.1fC) | first_breach_step=%d (%.1fC) | lead_time=%d min\n",
         label, firstWarnIdx + 1, firstWarnIdx >= 0 ? arr[firstWarnIdx].tempC : -99.0f,
         firstBreachIdx + 1, firstBreachIdx >= 0 ? arr[firstBreachIdx].tempC : -99.0f, leadMin);
}

int main() {
  srand(42);
  for (int i = 0; i < 250000; ++i) {
    float f[10];
    for (int j = 0; j < 10; ++j) f[j] = ((float)rand() / (float)RAND_MAX) * 40.0f - 10.0f;
    float hs = edge_ml_v8_heat_probability(f);
    float fs = edge_ml_v8_freeze_probability(f);
    if (!std::isfinite(hs) || hs < 0.0f || hs > 1.0f || !std::isfinite(fs) || fs < 0.0f || fs > 1.0f) {
      fprintf(stderr, "FAIL: fuzz out of bounds at %d\n", i);
      return 1;
    }
  }
  float nanVec[10] = {NAN, 5.0f, 0.1f, 0.0f, 0.0f, 0.0f, 0.5f, 3.0f, 0.0f, 0.0f};
  if (edge_ml_v8_heat_probability(nanVec) != 0.0f || edge_ml_v8_freeze_probability(nanVec) != 0.0f) {
    fprintf(stderr, "FAIL: NaN guard failed\n");
    return 1;
  }
  printf("[PASS] 250,000 random fuzz vectors + NaN/Inf guard verified.\n");
  run_replay_trace("HEAT", NEPAL_HEAT_REPLAY_DATA, NEPAL_HEAT_SAMPLE_COUNT, true);
  run_replay_trace("FREEZE", NEPAL_FREEZE_REPLAY_DATA, NEPAL_FREEZE_SAMPLE_COUNT, false);
  return 0;
}
