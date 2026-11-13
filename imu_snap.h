#pragma once
// Impact test (the "IMU" toy): finds slams in the QMI8658's 500 Hz FIFO samples and says what they were, so we can
// see whether a magnet snap to a metal surface (left/right side) can be told apart from setting it down, on its back
// or on its roof. Plain C++ (no ESPHome), so imu_snap_test.cpp can run it on the Mac.
//
// Frame: the screen at rotation 0 (landscape, standing upright): x right, y down, z into the screen (toward the back).
// Samples are the accelerometer's specific force in g, so standing still it reads 1 g *up* (0, -1, 0); the
// gravity direction ("down") is minus that. Measured: upright ay ≈ -1 g, on its back az ≈ -1 g (see the IMU lambda).
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace snap {
// Tuning knobs.
constexpr float IMPACT_G = 2.5f;     // a spike this far (g) from the last rest reading is a slam
constexpr float STILL_G = 0.08f;     // samples within this of their running mean (and of 1 g overall) are still
constexpr int STILL_MS = 250;        // still this long = at rest
constexpr int PEAK_MS = 40;          // after the first spike, the biggest one within this window counts
constexpr int SETTLE_MS = 2000;      // no rest by then: it was just moving
constexpr float SNAP_PURITY = 0.8f;  // share of the peak along x for a side snap
constexpr float SNAP_TILT = 12;      // degrees: a side snap doesn't turn it
constexpr float MATCH_DEG = 15;      // orientation match tolerance
constexpr float ROOF_DEG = 42.5f;    // roof slope vs the base. Calibration knob: use the measured "slope" here.
constexpr int SIDE_SIGN = 1;         // left side hits = the wall pushes it right (+x). Calibration knob: -1 to flip.
constexpr float DT_MS = 2;           // 500 Hz

struct V { float x, y, z; };
inline V sub(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline float len(V a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }
inline float angle(V a, V b) {  // degrees
  float c = (a.x * b.x + a.y * b.y + a.z * b.z) / (len(a) * len(b) + 1e-9f);
  return acosf(fmaxf(-1, fminf(1, c))) * 57.29578f;
}
inline V down_of(V f) { return {-f.x, -f.y, -f.z}; }

// Resting orientations, as the gravity direction in the screen frame. On the right roof slope the slope's outward
// normal, (sin, -cos) of ROOF_DEG, points down: (0.676, -0.737), the house turned 180 - 42.5 = 137.5° from upright.
struct Pose { const char *name; V down; };
inline const Pose POSES[] = {
  {"upright", {0, 1, 0}},     {"on back", {0, 0, 1}},       {"face down", {0, 0, -1}},
  {"left side", {-1, 0, 0}},  {"right side", {1, 0, 0}},    {"upside down", {0, -1, 0}},
  {"roof L", {-sinf(ROOF_DEG / 57.29578f), -cosf(ROOF_DEG / 57.29578f), 0}},
  {"roof R", {sinf(ROOF_DEG / 57.29578f), -cosf(ROOF_DEG / 57.29578f), 0}},
};
inline const char *pose_name(V f) {
  for (const auto &p : POSES)
    if (angle(down_of(f), p.down) < MATCH_DEG) return p.name;
  return "other";
}
// Tilt readouts of a rest reading: roll in the screen plane (0 upright, ±137.5 on a roof slope), pitch toward the
// back (+) or the screen (-), and slope = how far "down" is from the roof's peak (42.5 on a roof slope).
inline float roll(V f) { V d = down_of(f); return atan2f(d.x, d.y) * 57.29578f; }
inline float pitch(V f) { V d = down_of(f); return asinf(fmaxf(-1, fminf(1, d.z / (len(d) + 1e-9f)))) * 57.29578f; }
inline float slope(V f) { return angle(down_of(f), {0, -1, 0}); }

struct Event {
  char label[24];
  float peak_g, purity, tilt;  // tilt: degrees between the rest before and after
  char axis;                   // 'X' 'Y' 'Z' and its sign
  int sign;
  bool settled;
  V before, after;
  uint32_t n;  // counts events, so a reader can tell a new one
};

inline V mean{0, -1, 0}, rest{0, -1, 0};
inline bool has_rest = false;
inline int still_ms = 0;
enum State { IDLE, PEAK, SETTLE };
inline State state = IDLE;
inline int t_ms = 0;  // since the first spike
inline V peak{0, 0, 0}, before{0, -1, 0};
inline Event last{};

inline void finish(bool settled) {
  Event e{};
  e.peak_g = len(peak);
  float ax = fabsf(peak.x), ay = fabsf(peak.y), az = fabsf(peak.z);
  float big = fmaxf(ax, fmaxf(ay, az));
  e.axis = big == ax ? 'X' : big == ay ? 'Y' : 'Z';
  float c = e.axis == 'X' ? peak.x : e.axis == 'Y' ? peak.y : peak.z;
  e.sign = c > 0 ? 1 : -1;
  e.purity = big / (e.peak_g + 1e-9f);
  e.settled = settled;
  e.before = before;
  e.after = rest;
  e.tilt = settled ? angle(before, rest) : 0;
  if (!settled) snprintf(e.label, sizeof e.label, "MOVED");
  else if (e.axis == 'X' && e.purity >= SNAP_PURITY && e.tilt < SNAP_TILT)
    snprintf(e.label, sizeof e.label, "SNAP %s", e.sign * SIDE_SIGN > 0 ? "LEFT" : "RIGHT");
  else snprintf(e.label, sizeof e.label, "HIT > %s", pose_name(rest));
  e.n = last.n + 1;
  last = e;
  state = IDLE;
}

// The graph: per IMU read (50 ms), the biggest swing on each axis away from a slow average, in 0.1 g, signed.
constexpr int HIST = 80;  // 4 s
inline int8_t hist[HIST][3];
inline int head = 0, cur[3];
inline V slow{0, -1, 0};
inline V latest{0, -1, 0};
inline void graph(V f) {
  slow = {slow.x + (f.x - slow.x) * 0.01f, slow.y + (f.y - slow.y) * 0.01f, slow.z + (f.z - slow.z) * 0.01f};
  float d[3] = {f.x - slow.x, f.y - slow.y, f.z - slow.z};
  for (int i = 0; i < 3; i++) {
    int v = (int) lroundf(fmaxf(-12.7f, fminf(12.7f, d[i])) * 10);
    if (abs(v) > abs(cur[i])) cur[i] = v;
  }
  latest = f;
}
inline void push() {  // once per read: the swings so far become a column
  head = (head + 1) % HIST;
  for (int i = 0; i < 3; i++) { hist[head][i] = (int8_t) cur[i]; cur[i] = 0; }
}

// One 500 Hz sample (g). Returns true when it finished an event (then `last` holds it).
inline bool feed(V f) {
  graph(f);
  mean = {mean.x + (f.x - mean.x) * 0.1f, mean.y + (f.y - mean.y) * 0.1f, mean.z + (f.z - mean.z) * 0.1f};
  bool still = len(sub(f, mean)) < STILL_G && fabsf(len(f) - 1) < STILL_G;
  still_ms = still ? still_ms + (int) DT_MS : 0;
  if (still_ms >= STILL_MS) { rest = mean; has_rest = true; }
  switch (state) {
    case IDLE: {
      if (!has_rest) return false;
      V d = sub(f, rest);
      if (len(d) > IMPACT_G) { state = PEAK; t_ms = 0; peak = d; before = rest; }
      return false;
    }
    case PEAK: {
      V d = sub(f, before);
      if (len(d) > len(peak)) peak = d;
      if ((t_ms += (int) DT_MS) >= PEAK_MS) { state = SETTLE; still_ms = 0; }
      return false;
    }
    case SETTLE:
      t_ms += (int) DT_MS;
      if (still_ms >= STILL_MS) { finish(true); return true; }
      if (t_ms >= SETTLE_MS) { finish(false); return true; }
      return false;
  }
  return false;
}
}  // namespace snap
