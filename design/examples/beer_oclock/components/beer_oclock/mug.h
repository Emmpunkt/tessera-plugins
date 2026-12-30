#pragma once
// A mug of lager that fills: the top of its foam is this moment, on its way up to the mark of beer o'clock. It is the one
// thing on the tile with depth, so everything here is about light in glass and beer.
//
// How to draw a round thing without a picture of it: a glass seen from the side changes across and hardly down, so it is
// plain rectangles in columns, each a little darker towards the sides, and a few long lights over them. Only the handle and
// the foam are round both ways: those are masks. A board without PSRAM has room for one of them, the shade of the foam; the
// rest is drawn there from discs and rings.
#include "foam.h"
#include "pen.h"

namespace esphome::beer_oclock {

class Mug : public Drawing {
 public:
  // Everything is a share of the glass's height.
  static constexpr float BODY = 0.72f;    // how wide the glass is
  static constexpr float HANDLE = 0.27f;  // how far the handle stands out
  static constexpr float FULL = 0.115f;   // the mark of beer o'clock, from the rim down
  static constexpr float FLOOR = 0.885f;  // where the beer begins: over a thick foot
  static constexpr float SLIM = 0.72f;    // the narrowest it may get for its height, on a page that has more height than width
  static int width_of(int high, float slim = 1) { return int(lroundf(high * (BODY + HANDLE) * slim)); }
  static int high_of(int wide, float slim = 1) { return int(wide / ((BODY + HANDLE) * slim)); }

  // The glass with its rim's left end at x, y, `high` high; `share` of the way there, 1 is beer o'clock;
  // `slim`: narrower than it is of itself.
  void stand(int x, int y, int high, float share, float slim = 1) {
    share = std::clamp(share, 0.0f, 1.0f);
    if (x == x_ && y == y_ && high == h_ && share == share_ && slim == slim_) return;
    const bool other = high != h_ || slim != slim_;
    x_ = x, y_ = y, h_ = high, share_ = share, slim_ = slim;
    w_ = int(lroundf(high * BODY * slim));
    wall_ = std::max(2, int(lroundf(high * 0.034f)));
    inner_ = w_ - 2 * wall_;
    if (other) for (Mask *m : {&foam_mask_, &shade_mask_, &bend_, &shine_}) m->drop();
    pour();  // the foam first: it is what is looked at
    if (other) bend();
    again();
  }
  // Marks in the glass, one for each hour, when a page names them.
  void marks(int hours) { hours_ = hours; }
  // How high the top of the foam has come at this share, on the glass: what the marks and their names stand on.
  int surface(float share) const { return y_ + int(lroundf(h_ * (FLOOR - (FLOOR - FULL) * share))); }

 protected:
  // From the back to the front.
  void paint(const Pen &pen) override {
    if (h_ < 8) return;
    const lv_color_t white = ui::color(theme::INSTRUMENT_INK), night = ui::color(theme::INSTRUMENT), ink = ui::hue(Hue::INK);
    const lv_color_t gold = ui::pigment(Hue::YELLOW), amber = ui::pigment(Hue::ORANGE);
    if (bend_.made()) bend_.draw(pen, x_ + w_ - 1, y_ + handle_top(), ink);
    else bow(pen, ink);
    shine_.draw(pen, x_ + w_ - 1, y_ + handle_top(), white);
    pen.rect(x_, y_, w_, h_, std::max(2, int(h_ * 0.05f)), ink, 18);  // the glass itself
    if (share_ > 0) lager(pen, gold, amber, white, night);
    base(pen, amber, white);
    walls(pen, white, ink);
    if (share_ > 0) bubbles(pen, white);
    const lv_color_t cream = lv_color_mix(gold, white, 24);
    if (foam_mask_.made()) foam_mask_.draw(pen, foam_x_, foam_y_, cream);
    else if (share_ > 0) mounds(pen, cream);
    shade_mask_.draw(pen, foam_x_, foam_y_, lv_color_mix(amber, night, 200));
    lights(pen, white);
    etched(pen, white, ink);
  }

 private:
  // The beer, one column beside the other: a glow a little left of its middle, darker to its sides.
  void lager(const Pen &pen, lv_color_t gold, lv_color_t amber, lv_color_t white, lv_color_t night) const {
    const lv_color_t body = lv_color_mix(lv_color_mix(gold, amber, 138), night, 240), glow = lv_color_mix(white, gold, 70), brown = lv_color_mix(night, amber, 96);
    const int left = x_ + wall_, floor = surface(0), level = beer(), round = rounding(), step = std::max(1, inner_ / 150);
    // It goes on a little behind the foam.
    const int behind = int(h_ * 0.03f), head = level - (share_ < 1 ? std::min(behind, (level - surface(share_)) / 3) : behind);
    for (int i = 0, wide; i < inner_; i += wide) {
      wide = i < round || i >= inner_ - round ? 1 : std::min(step, inner_ - i);  // its round corners take single pixels
      const float u = 2 * (i + wide * 0.5f) / inner_ - 1, side = std::fabs(u);
      lv_color_t c = lv_color_mix(glow, body, int(150 * std::exp(-(u + 0.22f) * (u + 0.22f) * 9)));
      c = lv_color_mix(brown, c, int(std::min(210.0f, 150 * std::pow(side, 5.0f) + 34 * std::max(0.0f, u) + 14 * flute(u))));
      const float in = std::max(0.0f, round - std::min<float>(i + wide * 0.5f, inner_ - i - wide * 0.5f));
      const int lift = int(round - std::sqrt(std::max(0.0f, round * float(round) - in * in)));
      pen.rect(left + i, head, wide, floor - lift - head, 0, c);
    }
    fade(pen, left, level, inner_, floor - level, lv_color_mix(amber, night, 190), 0, 150, round);  // deeper towards the foot
  }
  // The thick foot of the glass takes the beer's light.
  void base(const Pen &pen, lv_color_t amber, lv_color_t white) const {
    const int floor = surface(0), foot = y_ + h_ - floor;
    fade(pen, x_ + wall_, floor, inner_, foot - wall_ / 2, amber, 110, 24, rounding());
    pen.rect(x_ + wall_ * 2, floor + foot * 0.52f, inner_ - wall_ * 2, std::max(1.0f, foot * 0.14f), LV_RADIUS_CIRCLE, white, 120);
  }
  // The empty part up to the rim, a little darker to its sides; the rim; and the two walls, each with a line of light.
  void walls(const Pen &pen, lv_color_t white, lv_color_t ink) const {
    const int step = std::max(1, inner_ / 150), round = rounding();
    for (int i = 0; i < inner_; i += step) {
      const float u = 2 * (i + step * 0.5f) / inner_ - 1;
      const int opa = int(52 * std::pow(std::fabs(u), 6.0f) + 9 * flute(u));
      if (opa > 2) pen.rect(x_ + wall_ + i, y_, std::min(step, inner_ - i), std::max(1, beer() - y_), 0, ink, opa);
    }
    pen.rect(x_, y_, w_, std::max(1, wall_ / 3), 0, ink, 40);
    for (const int x : {x_, x_ + w_ - wall_}) {
      pen.rect(x, y_, wall_, h_ - round, wall_ / 2, ink, 40);
      pen.rect(x + wall_ / 4.0f, y_ + wall_ / 2.0f, std::max(1.0f, wall_ * 0.32f), h_ - round * 1.6f, LV_RADIUS_CIRCLE, white, 130);
    }
  }
  // They rise in strings from a few spots on the floor, further apart and larger on their way up. A seed keeps them still.
  void bubbles(const Pen &pen, lv_color_t white) const {
    static constexpr float STRING[] = {0.36f, 0.47f, 0.61f, 0.70f, 0.81f};
    if (h_ < ui::mm(9)) return;
    uint32_t seed = 11;
    const auto next = [&seed]() { return float(((seed = seed * 1103515245u + 12345u) >> 16) & 0x7fff) / 32767.0f; };
    for (const float s : STRING) {
      float rise = next() * 0.04f;
      while (true) {
        rise += (0.022f + 0.05f * next()) * (0.7f + 1.6f * rise);
        const float y = surface(0) - rise * h_;
        const int size = std::max(2, int(lroundf(h_ * (0.006f + 0.010f * rise + 0.007f * next() * next()))));
        const float x = x_ + wall_ + inner_ * (s + 0.012f * std::sin(rise * 19 + s * 40) + 0.012f * (next() - 0.5f));
        if (y - size < beer() + h_ * 0.025f) break;
        pen.disc(x, y, size, white, 70 + int(100 * next()));
      }
    }
  }
  // The light on the glass: a window at the left, a thin line at the right.
  void lights(const Pen &pen, lv_color_t white) const {
    const int left = x_ + wall_, from = y_ + int(h_ * (share_ < 1 ? 0.05f : 0.225f)), high = y_ + int(h_ * 0.80f) - from;
    const auto light = [&](float at, float wide, int least, float down, float share, int top, int foot) {
      fade(pen, left + int(inner_ * at), from + int(high * down), std::max(least, int(inner_ * wide)), int(high * share), white, top, foot, LV_RADIUS_CIRCLE);
    };
    light(0.10f, 0.085f, 2, 0, 1, 170, 60);
    if (h_ >= ui::mm(9)) light(0.225f, 0.022f, 1, 0, 0.86f, 130, 30);
    light(0.90f, 0.03f, 1, 0.12f, 0.8f, 90, 40);
  }
  // A line in the glass for every hour; the topmost is the one it has to reach.
  void etched(const Pen &pen, lv_color_t white, lv_color_t ink) const {
    if (h_ < ui::mm(14) || share_ >= 1) return;
    const int thick = std::max(1, ui::px(2)), left = x_ + wall_;
    for (int i = hours_ ? 1 : 5; i <= 5; ++i) {
      const int y = surface(i / 5.0f);
      const bool wet = y > beer();
      const float wide = !hours_ ? 0.24f : i == 5 ? 0.30f : 0.08f;
      pen.rect(left + (hours_ ? 0 : inner_ * 0.66f), y - thick / 2, inner_ * wide, thick, LV_RADIUS_CIRCLE, wet ? white : ink, wet ? 200 : 150);
    }
  }

  // Where the beer stands under its foam. A full glass has the most of both: its foam is over the rim.
  int beer() const {
    if (share_ >= 1) return y_ + int(h_ * 0.16f);
    const int top = surface(share_);
    return top + std::min(int(h_ * 0.115f), (surface(0) - top) * 6 / 10);
  }
  int rounding() const { return std::max(1, int(h_ * 0.045f)); }
  int handle_top() const { return int(h_ * 0.17f); }
  // The glass is cut in flat panes: 1 where two of them meet, 0 in the middle of one.
  static float flute(float u) {
    const float a = std::asin(std::clamp(u, -1.0f, 1.0f)) / 3.14159f * 9 + 0.5f;
    const float t = std::fabs(a - std::floor(a) - 0.5f) * 2;
    return t * t * t * t;
  }
  // One colour that comes or goes from the top to the foot.
  static void fade(const Pen &pen, int x, int y, int w, int h, lv_color_t c, int from, int to, int radius) {
    if (w < 1 || h < 1) return;
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius = radius;
    d.bg_opa = LV_OPA_COVER;
    d.bg_grad.dir = LV_GRAD_DIR_VER;
    d.bg_grad.stops_count = 2;
    d.bg_grad.stops[0] = {c, lv_opa_t(from), 0};
    d.bg_grad.stops[1] = {c, lv_opa_t(to), 255};
    const lv_area_t a = {pen.ox + x, pen.oy + y, pen.ox + x + w - 1, pen.oy + y + h - 1};
    lv_draw_rect(pen.layer, &d, &a);
  }
  // Nothing is painted outside this box while it lives.
  struct Within {
    Within(const Pen &pen, int x, int y, int w, int h) : layer(pen.layer), was(pen.layer->_clip_area) {
      const lv_area_t box = {pen.ox + x, pen.oy + y, pen.ox + x + w - 1, pen.oy + y + h - 1};
      there = lv_area_intersect(&layer->_clip_area, &was, &box);
    }
    ~Within() { layer->_clip_area = was; }
    Within(const Within &) = delete;
    lv_layer_t *layer;
    lv_area_t was;
    bool there;
  };

  // The handle: a bar of glass bent round, seen by how it bends the light: dark at its two edges, clear in its middle.
  void bend() {
    const int w = width_of(h_, slim_) - w_ + 1, h = int(h_ * 0.60f);
    const float bar = h_ * 0.082f, half = bar / 2, r = h_ * 0.17f;
    const float x2 = w - half - 0.5f, x1 = -h_ * 0.3f, y1 = half + 0.5f, y2 = h - half - 0.5f;
    const float cx = (x1 + x2) / 2, cy = (y1 + y2) / 2, bx = (x2 - x1) / 2, by = (y2 - y1) / 2;
    // How far from the bar's middle line, in halves of its width: -1 is its inner edge, 1 its outer one.
    const auto across = [=](float x, float y) {
      const float qx = std::fabs(x - cx) - bx + r, qy = std::fabs(y - cy) - by + r, ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
      return (std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - r) / half;
    };
    const auto cover = [half](float d) { return std::clamp((1 - std::fabs(d)) * half + 0.5f, 0.0f, 1.0f); };
    bend_.soft(w, h, [&](float x, float y) {
      const float d = across(x, y), e = std::fabs(d);
      return cover(d) * (0.10f + 0.34f * e * e * e * e + 0.10f * std::clamp(y / h - 0.45f, 0.0f, 1.0f));
    });
    shine_.soft(w, h, [&](float x, float y) {
      const float d = across(x, y), a = (d - 0.30f) / 0.20f, b = (d + 0.45f) / 0.16f;
      return cover(d) * (0.80f * std::exp(-a * a) * (1 - 0.7f * y / h) + 0.35f * std::exp(-b * b));
    });
  }
  // The handle without its mask: rings of one pixel, dark at the bar's two edges.
  void bow(const Pen &pen, lv_color_t ink) const {
    const int bar = std::max(2, int(lroundf(h_ * 0.082f))), right = x_ + width_of(h_, slim_), top = y_ + handle_top(), high = int(h_ * 0.60f);
    const Within only(pen, x_ + w_, top, right - x_ - w_, high);  // the rest of the ring would lie behind the glass
    for (int i = 0; only.there && i < bar; ++i) {
      const float d = 2 * (i + 0.5f) / bar - 1;
      lv_draw_rect_dsc_t r;
      lv_draw_rect_dsc_init(&r);
      r.bg_opa = LV_OPA_TRANSP;
      r.border_color = ink;
      r.border_width = 1;
      r.border_opa = lv_opa_t(255 * (0.13f + 0.34f * d * d * d * d));
      r.radius = std::max(1, int(h_ * 0.21f) - i);
      const lv_area_t a = {pen.ox + x_ + w_ - int(h_ * 0.3f) + i, pen.oy + top + i, pen.ox + right - 1 - i, pen.oy + top + high - 1 - i};
      lv_draw_rect(pen.layer, &r, &a);
    }
  }

  // The foam for this share, and its masks: on a board without PSRAM only its shade, and only down to the beer.
  void pour() {
    foam_mask_.drop(), shade_mask_.drop();
    if (share_ <= 0) return;
    const bool crown = share_ >= 1;
    const int over = crown ? std::max(1, int(h_ * 0.04f)) : 0, level = beer();  // a crown reaches over the walls
    foam_x_ = crown ? x_ - over : x_ + wall_;
    foam_y_ = crown ? y_ - int(h_ * Foam::CROWN) : surface(share_);
    foam_.heap(crown, h_, crown ? w_ + 2 * over : inner_, y_ - foam_y_, level - foam_y_, over + wall_);
    const bool rich = ui::pictures();
    if (rich) foam_mask_.soft(foam_.w, foam_.h, [this](float x, float y) { return foam_.cover(x, y); });
    shade_mask_.soft(foam_.w, rich ? foam_.h : foam_.foot + int(h_ * 0.02f) + 1, [this](float x, float y) { return foam_.shade(x, y); });
  }
  // The foam without its mask: its mounds as discs, cut off where the beer begins, and what ran over the edge.
  void mounds(const Pen &pen, lv_color_t cream) const {
    const int foot = foam_.foot, bed = foam_.crown ? foam_.rim : std::min(int(h_ * 0.055f), foot / 2);
    {
      const Within only(pen, foam_x_, foam_y_, foam_.w, foot + 1);
      for (int i = 0; only.there && i < foam_.count; ++i) {
        const Foam::Lump &l = foam_.lumps[i];
        pen.disc(foam_x_ + l.x, foam_y_ + l.y, std::max(1, int(lroundf(2 * l.r))), cream);
      }
      if (only.there) pen.rect(x_ + wall_, foam_y_ + bed, inner_, foot - bed, 0, cream);
      if (only.there) pen.rect(x_ + wall_, foam_y_ + foot, inner_, 1, 0, cream, 110);  // it melts into the beer
    }
    if (foam_.crown) pen.rect(foam_x_ + foam_.w * Foam::RUN - h_ * Foam::THICK, y_, 2 * h_ * Foam::THICK, h_ * Foam::DROP, LV_RADIUS_CIRCLE, cream);
  }

  int x_ = 0, y_ = 0, h_ = 0, w_ = 0, wall_ = 2, inner_ = 0, hours_ = 0, foam_x_ = 0, foam_y_ = 0;
  float share_ = -1, slim_ = 1;
  Foam foam_;
  Mask foam_mask_, shade_mask_, bend_, shine_;
};

}  // namespace esphome::beer_oclock
