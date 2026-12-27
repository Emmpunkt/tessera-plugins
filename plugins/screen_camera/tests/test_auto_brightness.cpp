// clang++ -std=c++17 -Wall -Wextra -Werror -I components tests/test_auto_brightness.cpp -o /tmp/test_auto && /tmp/test_auto
// (from plugins/screen_camera). The brightness from the room's light (components/screen_camera/auto_brightness.h).
#include <cstdio>

#include "screen_camera/auto_brightness.h"

using namespace esphome::screen_camera;

static int failures = 0;
static void expect(bool good, const char *what) {
  if (!good) {
    printf("FAIL %s\n", what);
    ++failures;
  }
}
static int settled(RoomBrightness &room, float lux) {
  for (int s = 0; s < 60; s++) room.sample(lux);
  return room.part();
}

int main() {
  RoomBrightness room;
  expect(room.part() == 100, "the brightness as set before the first light level");
  expect(room.sample(0) && room.part() == 20, "the first light level counts at once");
  expect(!room.sample(0), "the same light again changes nothing");

  // The rooms measured: an evening with a lamp in between, a December noon the whole brightness.
  const int evening = settled(room, 3);
  expect(evening > 45 && evening < 75, "an evening with a lamp on is in between");
  expect(settled(room, 15) == 100, "noon is the whole brightness");
  expect(settled(room, 500) == 100, "sun is no more than the whole");
  expect(settled(room, 0.3f) == 20, "a dark room is the lowest");

  // A lamp goes on: most of the way within ten seconds, in steps that are seen as one move.
  int steps = 0;
  for (int s = 0; s < 10; s++) steps += room.sample(6);
  expect(room.part() > 60 && steps <= 8, "a lamp counts within ten seconds");

  // Light that wavers by a fifth leaves the glass alone.
  settled(room, 4);
  int moves = 0;
  for (int s = 0; s < 120; s++) moves += room.sample(s % 20 < 10 ? 4.4f : 3.6f);
  expect(moves == 0, "a wavering light moves nothing");
  // Someone passes for two seconds and halves the light.
  room.sample(2);
  expect(!room.sample(2) || room.part() > 50, "someone who passes hardly counts");

  room.reset();
  expect(room.part() == 100, "as set again once nothing measures");

  expect(!dims_awake(AutoBrightness::OFF) && !dims_standby(AutoBrightness::OFF), "off");
  expect(!dims_awake(AutoBrightness::STANDBY) && dims_standby(AutoBrightness::STANDBY), "in the screensaver");
  expect(dims_awake(AutoBrightness::AWAKE) && !dims_standby(AutoBrightness::AWAKE), "awake");
  expect(dims_awake(AutoBrightness::ALWAYS) && dims_standby(AutoBrightness::ALWAYS), "always");
  if (failures == 0) printf("auto brightness: all good\n");
  return failures == 0 ? 0 : 1;
}
