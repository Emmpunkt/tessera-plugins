#pragma once
// A road seen from above, with cars on it. It is a line of straights and quarter bends, and every place on it is one number:
// the distance from its start. So a car needs to know nothing of corners; it asks where it is and which way the road goes.
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include "pen.h"

namespace esphome::traffic {

struct Point { float x, y; };

class Road : public Drawing {
 public:
  // From the first corner to the last; two that follow each other lie level or upright of each other. `leg`: the straight on
  // which the cars stand still, counted from 0; -1 when they drive everywhere.
  void lay(std::initializer_list<Point> corners, int leg, int width, int bend) {
    const Point *p = corners.begin();
    const int legs = int(corners.size()) - 1;
    width_ = width, bend_ = bend;
    pieces_ = 0;
    length_ = 0;
    from_ = to_ = -1;
    for (int i = 0; i < legs && pieces_ + 2 <= MOST; ++i) {
      const Point way = towards(p[i], p[i + 1]);
      const bool bends = i + 1 < legs;
      const float in = i ? bend : 0, out = bends ? bend : 0;
      const float straight = std::max(0.0f, std::fabs(p[i + 1].x - p[i].x) + std::fabs(p[i + 1].y - p[i].y) - in - out);
      if (i == leg) {
        // The whole straight where it is short, the middle of it where it is long.
        const float spare = straight > width * 13 ? straight * 0.16f : width * 0.3f;
        from_ = length_ + spare, to_ = length_ + straight - spare;
      }
      add({p[i].x + way.x * in, p[i].y + way.y * in, way.x, way.y, straight});
      if (!bends) break;
      const Point next = towards(p[i + 1], p[i + 2]);
      Piece b{p[i + 1].x + (next.x - way.x) * bend, p[i + 1].y + (next.y - way.y) * bend, 0, 0, bend * QUARTER};
      b.turn = way.x * next.y - way.y * next.x > 0 ? 1 : -1;
      b.angle = std::atan2(-next.y, -next.x);
      add(b);
    }
    again();
  }

 protected:
  void paint(const Pen &pen) override {
    const lv_color_t ground = ui::color(theme::TRACK);
    for (int i = 0; i < pieces_; ++i) surface(pen, piece_[i], ground);
    for (const Place &end : {at(0), at(length_)}) pen.disc(end.x, end.y, width_, ground);

    const float car = width_ * 0.86f;
    if (from_ < 0) return drive(pen, car * 0.6f, length_, car);
    drive(pen, car * 0.6f, from_ - car * 1.2f, car);
    stand(pen, car);
    drive(pen, to_ + car * 1.8f, length_, car);
  }

 private:
  static constexpr int MOST = 9;                 // five straights and the bends between them
  static constexpr float QUARTER = 1.5707963f;  // of a circle
  // A straight from x, y in the direction dx, dy; or, where it turns, a bend around x, y that starts at `angle`.
  struct Piece {
    float x, y, dx, dy, length;
    int turn = 0;  // 1 clockwise, -1 the other way round
    float angle = 0;
  };
  struct Place { float x, y, dx, dy; };  // and which way the road goes there

  static Point towards(const Point &a, const Point &b) {
    const auto sign = [](float v) { return v > 0 ? 1.0f : v < 0 ? -1.0f : 0.0f; };
    return {sign(b.x - a.x), sign(b.y - a.y)};
  }
  void add(const Piece &p) {
    piece_[pieces_++] = p;
    length_ += p.length;
  }
  Place at(float s) const {
    int i = 0;
    while (i + 1 < pieces_ && s > piece_[i].length) s -= piece_[i++].length;
    const Piece &p = piece_[i];
    if (!p.turn) return {p.x + p.dx * s, p.y + p.dy * s, p.dx, p.dy};
    const float angle = p.angle + p.turn * s / bend_;
    return {p.x + bend_ * std::cos(angle), p.y + bend_ * std::sin(angle), -p.turn * std::sin(angle), p.turn * std::cos(angle)};
  }

  void surface(const Pen &pen, const Piece &p, lv_color_t ground) const {
    if (p.turn) {
      const float from = std::round((p.turn > 0 ? p.angle : p.angle - QUARTER) * 90 / QUARTER);
      return pen.arc(p.x, p.y, bend_ + width_ / 2, width_, from, from + 90, ground);
    }
    if (p.length < 1) return;
    const float w = p.dx ? p.length : width_, h = p.dy ? p.length : width_;
    pen.rect(p.x + p.dx * p.length / 2 - w / 2, p.y + p.dy * p.length / 2 - h / 2, w, h, 0, ground);
  }
  // Cars with room between them, never twice the same, or it would be a pattern and not a road.
  void drive(const Pen &pen, float s, float until, float length) const {
    static constexpr float ROOM[] = {2.6f, 3.3f, 2.3f, 3.8f};
    for (int n = 0; s < until; s += length * ROOM[n++ % 4]) {
      const Place place = at(s);
      const bool bent = std::fabs(place.dx) > 0.02f && std::fabs(place.dy) > 0.02f;
      if (bent && bend_ < length * 3) continue;  // so tight a bend turns under a car
      car(pen, place, length, ui::hue(Hue::GREY));
    }
  }
  // Bumper to bumper, and the road under them in their colour too, which is what you see from across the room.
  void stand(const Pen &pen, float length) const {
    const Place a = at(from_), b = at(to_);
    const float half = width_ / 2.0f, long_ = to_ - from_ + width_;
    pen.rect(std::min(a.x, b.x) - half, std::min(a.y, b.y) - half, std::fabs(b.x - a.x) + width_, std::fabs(b.y - a.y) + width_,
             LV_RADIUS_CIRCLE, ui::hue(Hue::RED), 56);
    const int cars = std::max(3, int((long_ - length * 0.5f) / (length * 1.3f)));
    const float step = (long_ - length * 0.4f) / cars;
    for (int i = 0; i < cars; ++i) car(pen, at(from_ - half + length * 0.2f + step * (i + 0.5f)), length, ui::hue(Hue::RED));
  }
  void car(const Pen &pen, const Place &at, float length, lv_color_t color) const {
    const float wide = std::max(3.0f, width_ * 0.46f), reach = (length - wide) / 2;
    if (std::fabs(at.dy) < 0.02f) pen.rect(at.x - length / 2, at.y - wide / 2, length, wide, wide * 0.4f, color);
    else if (std::fabs(at.dx) < 0.02f) pen.rect(at.x - wide / 2, at.y - length / 2, wide, length, wide * 0.4f, color);
    else pen.line(at.x - at.dx * reach, at.y - at.dy * reach, at.x + at.dx * reach, at.y + at.dy * reach, int(wide), color);
  }

  Piece piece_[MOST]{};
  int pieces_ = 0, width_ = 8, bend_ = 8;
  float length_ = 0, from_ = -1, to_ = -1;  // where the cars stand still, from here to here
};

}  // namespace esphome::traffic
