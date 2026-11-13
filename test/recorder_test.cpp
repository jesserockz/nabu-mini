// Recorder: a frame drawn as an update of the last one must come out the same as drawn from scratch.
// c++ -std=c++17 -Itest -I. test/recorder_test.cpp -o /tmp/recorder_test && /tmp/recorder_test
#include <cassert>
#include <cstdio>
#include "amoled_grid.h"
using esphome::Color;
struct Panel : esphome::display::Display {
  void draw_pixel_at(int, int, Color) override {}
  esphome::display::DisplayType get_display_type() override { return esphome::display::DISPLAY_TYPE_COLOR; }
  int get_width_internal() override { return 448; }
  int get_height_internal() override { return 368; }
};
static uint16_t conv(Color c) { return (c.r >> 3) << 11 | (c.g >> 2) << 5 | c.b >> 3; }
static int rows = 0;
static void dirty(int r0, int r1) { assert(0 <= r0 && r0 <= r1 && r1 < 448); rows += r1 - r0 + 1; }
struct Shape { int kind, x, y, a, b; Color c; };
static void draw(Recorder &r, const std::vector<Shape> &f) {
  r.fill(Color::BLACK);
  for (auto &s : f) {
    if (s.kind == 0) r.circle(s.x, s.y, s.a, s.c);
    else if (s.kind == 1) r.rect(s.x, s.y, s.a, s.b, s.c);
    else if (s.kind == 3) r.rsquare(s.x, s.y, s.a, s.b, s.c);
    else r.draw_pixel_at(s.x, s.y, s.c);
  }
}
int main() {
  static uint16_t inc[448 * 368], ref[448 * 368];
  Panel p;
  Recorder r(p, {inc, conv, dirty});
  auto shape = [] {  // some of them hang off the screen, some overlap
    return Shape{rand() % 4, rand() % 500 - 20, rand() % 420 - 20, rand() % 30, rand() % 30,
                 Color(rand() % 256, rand() % 256, rand() % 256)};
  };
  std::vector<Shape> f;
  for (int i = 0; i < 80; i++) f.push_back(shape());
  for (int frame = 0; frame < 400; frame++) {
    int k = rand() % 4;
    if (k == 0) f[rand() % f.size()] = shape();
    if (k == 1) f.insert(f.begin() + rand() % f.size(), shape());
    if (k == 2 && f.size() > 10) f.erase(f.begin() + rand() % f.size());
    if (k == 3) std::swap(f[rand() % f.size()], f[rand() % f.size()]);
    draw(r, f);
    r.flush();
    Recorder fresh(p, {ref, conv, dirty});
    draw(fresh, f);
    rows = 0;
    fresh.flush();
    assert(rows == 448);
    assert(memcmp(inc, ref, sizeof inc) == 0);
  }
  rows = 0;
  draw(r, f);
  assert(!r.flush() && rows == 0);  // nothing changed: nothing drawn or sent
  f.push_back({0, 200, 100, 9, 0, Color::WHITE});
  f.push_back({0, 300, 100, 9, 0, Color::WHITE});
  draw(r, f);
  assert(r.flush() && rows == 38);  // two new dots: their 19 columns each, not the 100 between
  // A rounded square with the dot's radius as its corner is the circle; with no corner, the plain square.
  for (auto [rs, same] : {std::pair{Shape{3, 100, 100, 9, 9, Color::WHITE}, Shape{0, 100, 100, 9, 0, Color::WHITE}},
                          {Shape{3, 100, 100, 9, 0, Color::WHITE}, Shape{1, 91, 91, 19, 19, Color::WHITE}}}) {
    Recorder a(p, {inc, conv, dirty}), b(p, {ref, conv, dirty});
    draw(a, {rs}); a.flush(); draw(b, {same}); b.flush();
    assert(memcmp(inc, ref, sizeof inc) == 0);
  }
  puts("recorder ok");
}
