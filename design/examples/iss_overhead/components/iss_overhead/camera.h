#pragma once
// Where the globe hangs on the card, and how large: that is found and not chosen. No LVGL in here.
//
// The camera looks level at the path between the house and the station, so both stand on the edge of the globe, against the
// stars, as far apart as they are. The nearer the station comes, the nearer the camera: over the house there is only the
// horizon left, the house on it and the station high above. Then it takes the largest globe on which both have room, with
// the words over it and not on it.
#include "globe.h"

namespace esphome::iss_overhead {

struct Spot { float x = 0, y = 0; };

struct Camera {
  // What it is given, in pixels from the card's top left corner.
  int w = 0, h = 0;
  float corner = 0;                              // the card's own round corners, which nothing may be drawn over
  float left = 0, top = 0, right = 0, foot = 0;  // where the house and the station may stand
  float words_x = 0, words_y = 0;                // the words' far corner: the globe keeps under them
  bool beside = false;                           // the words fill the left from top to foot: the globe keeps right of them
  int room = 0;                                  // the most pixels its air may take, on a board with little memory; 0 for no limit
  float dark_foot = 0;                           // how high over the foot the globe is left dark for words, 0 for none
  float house = 10, station = 20, mm = 6;        // how large the two are, and a millimetre
  float lean = 20;                               // how far the path leans to the left, in degrees
  V home, iss, way;                              // the house, the station, and the way it flies

  // What it finds.
  V ex, ey, ez;                        // right, up and towards the eye
  float r = 1, cx = 0, cy = 0;         // the globe
  float ring = ORBIT;                  // how far out the station's way is drawn: far off it is larger than its height, and must clear the air
  Spot house_at, iss_at;
  float house_tilt = 0, iss_tilt = 0;
  float near = 0;                      // 1 while it passes over
  int x0 = 0, y0 = 0, x1 = 0, y1 = 0;  // the part of the card in which the air and the globe are seen

  void look() {
    aim();
    for (r = h * 12.0f; r > h * 0.12f; r *= 0.975f) {
      hang();
      if (fits()) break;
    }
    house_at = spot(home), iss_at = station_at();
    // A globe that is seen whole hangs in the middle of a low tile, with the station over it.
    if (beside) {
      const float down = std::max(0.0f, (h - (cy + r) - (iss_at.y - station * 0.42f)) / 2);
      cy += down, house_at.y += down, iss_at.y += down;
      frame();
    }
    house_tilt = std::atan2(dot(home, ex), dot(home, ey));
    // Its wings lie across the way it flies; coming at the glass or leaving it, they lie level but for a little.
    const float vx = dot(way, ex), vy = dot(way, ey);
    iss_tilt = std::hypot(vx, vy) < 0.25f ? -0.35f : std::atan2(-vy, vx) + PI / 2;
    if (iss_tilt > PI / 2) iss_tilt -= PI;
  }

  float apart() const { return std::acos(std::clamp(dot(home, iss), -1.0f, 1.0f)) * 180 / PI; }
  bool horizon() const { return near > 0.5f; }  // so close by that only the horizon is seen
  // Where a point stands on the card, and whether the globe hides it.
  Spot spot(const V &p) const { return {cx + r * dot(p, ex), cy - r * dot(p, ey)}; }
  bool behind(const V &p) const {
    const float x = dot(p, ex), y = dot(p, ey);
    return dot(p, ez) < 0 && x * x + y * y < 1;
  }
  // How far the air reaches, in pixels: its bright line, the haze over that, and where nothing is left of it.
  float thin() const { return std::clamp(r * 0.012f, 1.2f, h * 0.022f); }
  float wide() const { return std::clamp(r * 0.055f, 3.0f, room ? std::max(3.0f, h * (0.045f - 0.02f * near)) : h * 0.13f); }
  float span() const { return wide() * (room ? 2.6f : 5) + (room ? 1 : 4); }

  // How much light there is at this height: words at the foot stand on the dark side of the globe.
  float quiet(float y) const {
    if (dark_foot <= 0) return 1;
    const float dark = h - dark_foot * 1.02f, soft = std::min(dark_foot * (room ? 0.7f : 2.2f), h * 0.22f);
    return 1 - (room ? 1 : 0.80f) * smooth(dark - soft, dark, y);
  }
  // 0 behind the words, 1 clear of them: what comes from the left starts right of them.
  float clear(float x, float y) const {
    return std::max(smooth(words_x + mm * 0.5f, words_x + mm * 0.5f + w * 0.12f, x), smooth(words_y + mm * 0.4f, words_y + mm * 1.4f, y));
  }
  // How much of a pixel the card's round corners leave.
  float card(float x, float y) const {
    const float dx = std::max({corner - x, x - (w - corner), 0.0f}), dy = std::max({corner - y, y - (h - corner), 0.0f});
    return dx > 0 && dy > 0 ? std::clamp(corner - std::sqrt(dx * dx + dy * dy) + 0.5f, 0.0f, 1.0f) : 1;
  }

 private:
  // Which way is right, up and towards the eye.
  void aim() {
    const float angle = apart();
    near = 1 - smooth(12, 30, angle);
    ey = unit(home * (1 + 40 * near) + iss);
    V to = iss - home;
    to = unit(to - ey * dot(to, ey));
    // Close by, the camera looks across the way it flies, or it would come straight at the glass.
    V along = unit(way - ey * dot(way, ey));
    if (dot(along, to) < 0 && near < 1) along = along * -1;
    ex = to * (1 - near) + along * near;
    ex = unit(ex - ey * dot(ex, ey));
    const float turn = -lean * smooth(20, 70, angle) * (1 - smooth(120, 170, angle)) * PI / 180;
    const V x = ex * std::cos(turn) - ey * std::sin(turn), y = ex * std::sin(turn) + ey * std::cos(turn);
    ex = x, ey = y;
    ez = cross(ex, ey);
  }
  Spot station_at() const { return {cx + r * (ring * dot(iss, ex)), cy - r * (ring * dot(iss, ey))}; }

  // Hangs a globe of this size: the station in its corner, and the edge under the words.
  void hang() {
    ring = std::max(ORBIT, 1 + (station * 0.58f + near * house * 1.7f) / r);
    const float sx = ring * dot(iss, ex), sy = ring * dot(iss, ey), hx = dot(home, ex);
    // Far off the station stands at the right; over the house the two stand together, either side of the middle.
    const float at = right - station * 0.55f, mid = std::max(words_x * near, left) * 0.42f + right * 0.58f;
    cx = (at - r * sx) * (1 - near) + (std::min(at, mid + r * (sx - hx) / 2) - r * sx) * near;
    cy = top + station * (0.42f + 0.10f * near) + r * sy;
    constexpr int LOOKS = 32;
    for (int i = 0; i <= LOOKS; ++i) {
      const float x = w * i / float(LOOKS);
      const bool under = x < words_x + house && !(beside && horizon());
      keep_under(x, r, under ? words_y + (horizon() ? mm * 0.8f : house * 1.5f + 2) : top + mm);
      if (under && !beside && !horizon()) keep_under(x, r * ring, words_y + mm * 0.7f);  // the way it flies, too
    }
    frame();
  }
  // Lowers the globe until a circle this large round it is under y, at x.
  void keep_under(float x, float out, float y) {
    const float dx = x - cx;
    if (std::fabs(dx) < out) cy = std::max(cy, y + std::sqrt(out * out - dx * dx));
  }
  bool fits() const {
    const Spot at = spot(home);
    const float wall = beside && horizon() ? words_x + mm * 0.5f : left;
    const float low = room && horizon() && dark_foot <= 0 ? h * 0.92f : foot - near * 0.12f * h;
    return at.x >= wall + house * 0.6f && at.x <= right - house * 0.6f && at.y <= low && station_at().y + station * 0.4f <= foot &&
           (!room || (x1 - x0) * (y1 - y0) <= room) && (!beside || cy - r <= h * 0.42f);
  }
  void frame() {
    const float from = beside && horizon() ? words_x : 0, s = span(), dx = std::clamp(cx, from, float(w)) - cx;
    x0 = std::max(from, std::floor(cx - r - s)), x1 = std::min(float(w), std::ceil(cx + r + s));
    y0 = std::clamp(cy - std::sqrt(std::max(0.0f, r * r - dx * dx)) - s, 0.0f, float(h));
    y1 = std::min(room && dark_foot > 0 ? h - dark_foot : float(h), cy + r + s);
    x1 = std::max(x0, x1), y1 = std::max(y0, y1);
  }
};

}  // namespace esphome::iss_overhead
