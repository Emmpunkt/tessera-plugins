#pragma once
// One night as a letter Z. How wide it is, the tile decides (the hours); this decides how it is drawn:
//
//   nobody woke up    a heavy letter
//   up once           the same letter in a light cut
//   up twice or more  the slope between the two bars goes to and fro, once more and thinner for every time
//   empty             its outline: the letter is there, the night is not
#include <array>
#include "pen.h"

namespace esphome::slept_well {

class Zed : public Drawing {
 public:
  static constexpr int BAD = 2;  // from so many times up it was no good night
  void fit(int w, int h, int woke, bool empty = false) {
    w_ = w, h_ = h, empty_ = empty, n_ = 0;
    if (woke < BAD) letter(woke ? 0.15f : 0.235f);
    else spring(woke);
    if (!empty_) {
      // A flat shape: where there is no memory for a picture, strips of it do as well.
      const auto shade = [&](float x, float y) { return at(x, y); };
      if (ui::pictures()) mask_.fill(w, h, shade);
      else strips_.fill(w, h, shade);
    }
    again();
  }
  void ink(lv_color_t c) {
    ink_ = c;
    again();
  }

 protected:
  void paint(const Pen &pen) override {
    if (empty_) outline(pen);
    else if (ui::pictures()) mask_.draw(pen, 0, 0, ink_);
    else strips_.draw(pen, 0, 0, ink_);
  }

 private:
  // A stroke between the two bars. Standing, it is `thick` from left to right and leans so much for each pixel down; lying, it is
  // `thick` from top to foot and leans so much for each pixel to the right. `across`: from that to its real thickness.
  struct Stroke { float from, to, x, y, lean, thick, across; bool lying; };

  void letter(float weight) {
    bar_ = std::min(h_, w_ * 1.45f) * weight;  // a narrow letter has thinner bars, or its slope drowns in them
    const float rise = std::max(1.0f, h_ - 2 * bar_), thick = bar_ * (1 + 0.15f * std::clamp(w_ / h_ - 1, 0.0f, 2.0f));
    // How wide the slope is cut depends on how it leans, and that on how wide it is: a few times round settles it.
    float cut = thick;
    for (int i = 0; i < 6; ++i) cut = std::min(thick * std::hypot(w_ - cut, rise) / rise, w_ * 0.62f);
    strokes_[n_++] = {bar_ - 0.5f, h_ - bar_ + 0.5f, w_ - cut, bar_, -(w_ - cut) / rise, cut, rise / std::hypot(w_ - cut, rise), false};
  }
  void spring(int woke) {
    int times = std::min({2 * woke + 1, int(strokes_.size()), int(h_ / 4.6f)});  // none finer than can be seen
    times = std::max(3, times - (times % 2 == 0));                               // an odd number: from the right to the left
    bar_ = std::max(2.0f, std::min(h_ * 0.62f / (times + 1), w_ * 0.24f));
    const float step = (h_ - bar_) / times;
    for (int i = 0; i < times; ++i) {
      const bool back = i % 2;
      strokes_[n_++] = {step * i, step * (i + 1) + bar_, back ? 0 : w_, step * i, step / (back ? w_ : -w_), bar_, w_ / std::hypot(w_, step), true};
    }
  }
  // How much of the pixel around x, y is letter.
  float at(float x, float y) const {
    const auto cover = [](float deep) { return std::clamp(deep + 0.5f, 0.0f, 1.0f); };
    float on = std::max(cover(bar_ - y), cover(y - (h_ - bar_)));
    for (int i = 0; i < n_ && on < 1; ++i) {
      const Stroke &s = strokes_[i];
      if (y < s.from || y > s.to) continue;
      const float in = s.lying ? y - s.y - (x - s.x) * s.lean : x - s.x - (y - s.y) * s.lean;  // past its first edge
      on = std::max(on, cover(std::min(in, s.thick - in) * s.across));
    }
    return on;
  }
  void outline(const Pen &pen) const {
    const int line = std::max(1, int(h_ / 28));
    const float o = line / 2.0f, r = w_ - o - 1, f = h_ - o - 1, cut = strokes_[0].thick;
    const float corner[][2] = {{o, o}, {r, o}, {r, bar_}, {cut, f - bar_}, {r, f - bar_}, {r, f}, {o, f}, {o, f - bar_}, {r - cut, bar_}, {o, bar_}};
    for (int i = 0, n = std::size(corner); i < n; ++i) pen.line(corner[i][0], corner[i][1], corner[(i + 1) % n][0], corner[(i + 1) % n][1], line, ink_);
  }

  float w_ = 0, h_ = 0, bar_ = 0;
  bool empty_ = false;
  std::array<Stroke, 7> strokes_{};
  int n_ = 0;
  lv_color_t ink_{};
  Mask mask_;
  Strips strips_;
};

}  // namespace esphome::slept_well
