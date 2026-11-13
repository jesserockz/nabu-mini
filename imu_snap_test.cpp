// clang++ -std=c++17 imu_snap_test.cpp -o /tmp/snap && /tmp/snap
#include "imu_snap.h"
#include <cassert>
#include <cstring>

static void hold(snap::V f, int ms) { for (int t = 0; t < ms; t += 2) snap::feed(f); }
static void spike(snap::V base, snap::V d) { for (int i = 0; i < 3; i++) snap::feed({base.x + d.x, base.y + d.y, base.z + d.z}); }

int main() {
  const snap::V up{0, -1, 0}, back{0, 0, -1};
  // Left side slams onto a fridge door: +x spike, stays upright.
  hold(up, 500);
  spike(up, {6, 0.5f, 0});
  hold(up, 500);
  assert(!strcmp(snap::last.label, "SNAP LEFT"));
  // Set down hard: y spike, not a snap.
  spike(up, {0.3f, -5, 0});
  hold(up, 500);
  assert(!strncmp(snap::last.label, "HIT", 3));
  // Slammed onto its back: ends "on back".
  spike(up, {0, 0, -4});
  hold(back, 500);
  assert(!strcmp(snap::last.label, "HIT > on back") && snap::last.tilt > 80);
  // Onto the right roof slope: 137.5° roll, 42.5° slope.
  float s = sinf(snap::ROOF_DEG / 57.29578f), c = cosf(snap::ROOF_DEG / 57.29578f);
  snap::V roof{-s, c, 0};
  spike(back, {-3, 3, 0});
  hold(roof, 500);
  assert(!strcmp(snap::last.label, "HIT > roof R"));
  assert(fabsf(snap::roll(roof) - 137.5f) < 0.1f && fabsf(snap::slope(roof) - 42.5f) < 0.1f);
  // Turning it over slowly never counts.
  uint32_t n = snap::last.n;
  for (int i = 0; i <= 90; i++) hold({0, -cosf(i / 57.3f), -sinf(i / 57.3f)}, 20);
  assert(snap::last.n == n);
  puts("ok");
}
