#pragma once
// Who sits there, as one drawing: the chair, the desk and the person, each in one colour. person.h has their shapes. A shape
// becomes a picture (Mask or Strips, pen.h) when something about it changed, every minute and a half at most.
#include <memory>
#include "desk.h"
#include "pen.h"
#include "person.h"

namespace esphome::stand_up {

struct Paints {
  lv_color_t body, soft, ground;  // who it is about; the furniture; the card it all stands on
  bool operator==(const Paints &o) const { return lv_color_eq(body, o.body) && lv_color_eq(soft, o.soft) && lv_color_eq(ground, o.ground); }
};
// Counting, asking, resting: the hue says which. The furniture is a fifth of ink on the card, so it stays behind in both looks.
inline Paints paints_of(State state) {
  const lv_color_t ground = ui::card_color();
  return {ui::hue(state == State::DUE ? Hue::ORANGE : state == State::STANDING ? Hue::GREEN : Hue::INDIGO), lv_color_mix(ui::color(theme::INK), ground, 46), ground};
}

class Figure : public Drawing {
 public:
  // In metres. Sitting: how high, how wide with the whole desk and with half of it. Standing: how high and how wide with the arms.
  static constexpr float TALL = 1.385f, WIDE = 1.46f, NARROW = 1.165f, UP = 2.02f, REACH = 1.68f;
  static int width_at(int height, State state, bool half) { return int(height / shape_of_it(state, half)); }
  static int height_at(int width, State state, bool half) { return int(width * shape_of_it(state, half)); }
  // How much of its height there is something to see in: a head on the desk, and an empty chair, leave the top free.
  static float seen(State state) { return state == State::DUE ? 0.77f : state == State::AWAY ? 0.76f : 1; }
  // First what it shows, then where it stands. `sunk`: 0 upright, 1 asleep.
  void set(State state, float sunk, int pose) {
    sunk = std::round(sunk * 30) / 30;  // as many steps as anybody sees
    if (state != state_ || sunk != sunk_ || pose != pose_) old_ = true;
    state_ = state, sunk_ = sunk, pose_ = pose;
    colour();
  }
  // Another look, or another card under it: the masks stay, they only take another colour.
  void colour() {
    const Paints paints = paints_of(state_);
    if (!(paints == paints_)) paints_ = paints, again();
  }
  // `half`: a small room, with the near half of the desk and no laptop.
  void put(int x, int y, int w, int h, bool half) {
    if (!old_ && x == x_ && y == y_ && w == w_ && h == h_ && half == half_) return;
    old_ = false;
    x_ = x, y_ = y, w_ = w, h_ = h, half_ = half;
    place(x, y, w, h);
    if (state_ == State::STANDING) k_ = std::min(h_ / UP, w_ / REACH), ox_ = w_ - REACH / 2 * k_;
    else k_ = std::min(h_ / TALL, w_ / (half_ ? NARROW : WIDE)), ox_ = w_ - (half_ ? .840f : 1.145f) * k_;
    for (int i = 0; i < THINGS; ++i) work_out(i);
    again();
  }

 protected:
  void paint(const Pen &pen) override {
    for (int i = 0; i < THINGS; ++i) {
      const lv_color_t c = subject(i) ? paints_.body : paints_.soft;
      if (part_[i].mask.made()) part_[i].mask.draw(pen, part_[i].x, part_[i].y, c);
      else part_[i].strips.draw(pen, part_[i].x, part_[i].y, c);
    }
  }

 private:
  enum { CHAIR, DESK, BODY, THINGS };  // from the back to the front
  static float shape_of_it(State state, bool half) { return state == State::STANDING ? UP / REACH : TALL / (half ? NARROW : WIDE); }
  // Whom or what the picture is about: the person, or the chair they left.
  bool subject(int i) const { return i == BODY || (i == CHAIR && state_ == State::AWAY); }
  std::unique_ptr<Outline> shape(int i) const {
    const bool up = state_ == State::STANDING;
    if (up ? i != BODY : i == BODY && state_ == State::AWAY) return nullptr;
    std::unique_ptr<Outline> o(new (std::nothrow) Outline);
    if (!o) return o;
    if (up) standing(*o, pose_);
    else if (i == BODY) sitting(*o, sunk_);
    else if (i == CHAIR) chair(*o);
    else desk(*o, half_);
    return o;
  }
  // One of them as a picture, only as large as it is. A board without PSRAM keeps it in strips, a quarter of the mask's memory:
  // the words beside it want the rest.
  void work_out(int i) {
    auto &p = part_[i];
    p.mask.drop();
    p.strips.fill(0, 0, [](float, float) { return 0.0f; });
    const auto o = shape(i);
    if (!o) return;
    float x1, y1, x2, y2;
    o->bounds(x1, y1, x2, y2);
    p.x = std::max(0, int(ox_ + x1 * k_) - 1), p.y = std::max(0, int(h_ - y2 * k_) - 1);
    const int w = std::min(w_, int(ox_ + x2 * k_) + 2) - p.x, h = h_ - p.y;
    using Room = std::unique_ptr<void, void (*)(void *)>;
    const Room rows(roomy::allocate(sizeof(float) * 2 * Outline::columns(w, k_)), roomy::release);
    const Room once(ui::pictures() ? nullptr : roomy::allocate(size_t(w) * h), roomy::release);
    uint8_t *to = ui::pictures() ? p.mask.open(w, h) : static_cast<uint8_t *>(once.get());
    if (!rows || !to) return;
    o->paint(to, w, h, k_, ox_ - p.x, h, static_cast<float *>(rows.get()));
    if (once) p.strips.fill(w, h, [&](float x, float y) { return to[int(y) * w + int(x)] / 255.0f; });
  }

  State state_ = State::AWAY;
  float sunk_ = 0, k_ = 1, ox_ = 0;  // pixels per metre, and where the hip's plumb line stands
  int pose_ = 0, x_ = -1, y_ = -1, w_ = 0, h_ = 0;
  bool half_ = false, old_ = true;
  Paints paints_{};
  struct { Mask mask; Strips strips; int x = 0, y = 0; } part_[THINGS];
};

}  // namespace esphome::stand_up
