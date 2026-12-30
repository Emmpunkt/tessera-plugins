#pragma once
#include "figure.h"

namespace esphome::stand_up {

// Today as the floor under the desk, from the first time they sat down until now: every stretch of sitting pale, every time up
// in the full colour. Without a day (`desk` is null) only a floor.
class Today : public Drawing {
 public:
  void set(const Desk *desk, uint32_t epoch, const Paints &paints, int x, int y, int w, int h) {
    place(x, y, w, h);
    Piece pieces[MOST];
    int n = 0;
    const int all = desk ? desk->count() : 0, least = std::max(h, ui::px(6)), gap = std::max(2, ui::px(3));
    const uint32_t from = all ? desk->at(0).from : 0, to = std::max(from + 1, all && desk->at(all - 1).to ? desk->at(all - 1).to : epoch);
    for (int i = 0; i < all && n < MOST; ++i) {
      const auto &s = desk->at(i);
      const bool last = i == all - 1;
      const int left = int(int64_t(w) * (s.from - from) / (to - from)), right = int(int64_t(w) * ((s.to ? s.to : to) - from) / (to - from));
      // What goes on now is always in it, however short.
      const int most = last ? w : w - least - gap;
      const int x = std::min(n ? std::max(left, pieces[n - 1].x + pieces[n - 1].w + gap) : 0, last ? w - least : w);
      if (x + least > most) continue;
      pieces[n++] = {int16_t(x), int16_t(std::max(least, std::min(most, right - (s.up ? 0 : gap)) - x)), s.up};
    }
    if (n) pieces[n - 1].w = int16_t(w - pieces[n - 1].x);
    if (n == n_ && w == w_ && h == h_ && paints == paints_ && std::equal(pieces, pieces + n, pieces_)) return;
    std::copy(pieces, pieces + n, pieces_);
    n_ = n, w_ = w, h_ = h, paints_ = paints;
    again();
  }

 protected:
  void paint(const Pen &pen) override {
    const lv_color_t pale = lv_color_mix(paints_.body, paints_.ground, 80);
    if (!n_) return pen.rect(0, 0, w_, h_, LV_RADIUS_CIRCLE, paints_.soft);
    for (int i = 0; i < n_; ++i) pen.rect(pieces_[i].x, 0, pieces_[i].w, h_, LV_RADIUS_CIRCLE, pieces_[i].up ? paints_.body : pale);
  }

 private:
  static constexpr int MOST = 64;
  struct Piece {
    int16_t x, w;
    bool up;
    bool operator==(const Piece &o) const { return x == o.x && w == o.w && up == o.up; }
  };
  Piece pieces_[MOST]{};
  int n_ = 0, w_ = 0, h_ = 0;
  Paints paints_{};
};

}  // namespace esphome::stand_up
