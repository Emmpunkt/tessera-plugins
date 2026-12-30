#pragma once
// Where the station goes from where it is now: round in 93 minutes, while the earth turns under it. And what a person
// calls the place it is over, and the side of the sky to look at.
#include "globe.h"
#include "places.h"

namespace esphome::iss_overhead {

struct Flight {
  V home, at, way;  // of the earth's own axes at the start; `way` is the direction it flies, a unit
  static constexpr float ROUND = 5574, PASS = 12;  // seconds; how near, in degrees along the ground, counts as over the house

  static Flight from(const V &home, float lat, float lon, bool north) {
    Flight f;
    f.home = home;
    f.at = on_map(lat, lon);
    // It never comes further north or south than 51.6 degrees: that fixes the way it flies at each latitude.
    const float lean = std::asin(std::clamp(std::cos(51.64f * PI / 180) / std::cos(lat * PI / 180), -1.0f, 1.0f));
    const float course = north ? lean : PI - lean;
    const V east = unit(cross({0, 0, 1}, f.at)), up = cross(f.at, east);
    f.way = unit(east * std::sin(course) + up * std::cos(course));
    return f;
  }
  // The same flight, so many seconds later.
  Flight after(float seconds) const {
    const float a = seconds * 2 * PI / ROUND, b = -seconds * 2 * PI / 86164;  // along its way, and the earth under it
    const float c = std::cos(b), s = std::sin(b);
    const auto turn = [c, s](const V &p) { return V{p.x * c - p.y * s, p.x * s + p.y * c, p.z}; };
    Flight f = *this;
    f.at = unit(turn(at * std::cos(a) + way * std::sin(a)));
    f.way = turn(way * std::cos(a) - at * std::sin(a));
    f.way = unit(f.way - f.at * dot(f.way, f.at));
    return f;
  }
  float apart() const { return std::acos(std::clamp(dot(home, at), -1.0f, 1.0f)) * 180 / PI; }
  bool passing() const { return apart() < PASS; }
  // In a straight line, as a laser would measure it.
  float distance() const { return EARTH * std::sqrt(1 + ORBIT * ORBIT - 2 * ORBIT * dot(home, at)); }
  // Minutes until it comes over the house, or until it is gone; -1 when neither happens within a day.
  int minutes() const {
    const bool now = passing();
    for (float t = 30; t < 86400;) {
      const Flight then = after(t);
      if (then.passing() != now) return std::max(1, int(t + 30) / 60);
      // It covers four degrees in a minute, so from far off the next look can wait.
      t += std::max(30.0f, now ? 0 : (then.apart() - PASS) / 4.2f * 60);
    }
    return -1;
  }
  // How high over the horizon of the house, in degrees, and on which of its eight sides.
  float high() const { return std::atan2(dot(home, at) - 1 / ORBIT, std::sin(apart() * PI / 180)) * 180 / PI; }
  int side() const {
    const V east = unit(cross({0, 0, 1}, home)), north = cross(home, east);
    return int(std::lround(std::atan2(dot(at, east), dot(at, north)) / (PI / 4)) + 8) % 8;
  }
  const char *over() const;
};

// The nearest of the names of its own kind, land or water.
inline const char *Flight::over() const {
  const float lat = latitude(at) * 10, lon = longitude(at) * 10;
  bool land = false;  // an odd number of shores lies west of it
  Atlas::each_shore(lat, [&](float shore) { land ^= lon > shore; });
  const char *best = "pacific";
  float most = -2;
  const auto nearest = [&](const auto &names) {
    for (const places::Place &p : names)
      if (const float close = dot(on_map(p.lat, p.lon), at); close > most) most = close, best = p.key;
  };
  if (land) nearest(places::LAND);
  else nearest(places::SEA);
  return best;
}

}  // namespace esphome::iss_overhead
