#pragma once
// A word that lies on a floor and runs away from you, as letters painted on a road do: its far edge is narrower than its near one,
// and what is further away is lower. Straight lines stay straight, so it lies in the same plane as everything else that is drawn
// with the same share.
//
//   word_.make(c.parent);
//   word_.fit("FREE", w, h, 0.5f, ink);          // w: its near edge, 0.5: how much of that its far edge is
//   word_.put((w_ - word_.width()) / 2, foot - word_.height());
//
// It is drawn from the outlines in letters.h, sharp at any size. A board without PSRAM is built without those and takes the
// letters of the screen's own font, and where there is no memory for a picture the word is an ordinary label.
#include <array>
#include "pen.h"

namespace esphome::bathroom_free {

class FloorWord : public Drawing {
 public:
  void make(lv_obj_t *parent) {
    parent_ = parent;
    Drawing::make(parent);
  }
  // As wide as `w` and as high as `h`, as far as its letters bear it; width() and height() say what it became.
  void fit(const std::string &word, int w, int h, float far, lv_color_t ink) {
    ink_ = ink, far_ = std::clamp(far, 0.2f, 0.95f);
    mask_.drop();
    tessera::List<Edge> edges;
    if (ui::pictures()) outlines(word, edges);
    const float own = edges.empty() ? size_in_font(word) : size_of(edges);  // its width over its height
    const float middle = (1 + far_) / 2;                                   // of its near edge: how wide it is halfway
    w_ = std::min(w, int(WIDEST * own * h / middle));
    h_ = std::min(h, int(w_ * middle / (TALLEST * own)));
    // Never more than seven tenths of what all pictures together may have, so its size does not hang on its neighbours.
    const float many = float(w_) * h_ / (Mask::most() * 0.7f);
    if (many > 1) w_ /= std::sqrt(many), h_ /= std::sqrt(many);
    if (edges.empty()) from_font(word);
    else from_outlines(edges);
    if (label_) ui::show(label_, false);
    show(mask_.made());
    if (!mask_.made()) plain(word, w, h);
    again();
  }
  int width() const { return w_; }
  int height() const { return h_; }
  void put(int x, int y) {
    if (mask_.made()) place(x, y, w_, h_);
    else ui::put(label_, x, y, w_ + 1);
  }

 protected:
  void paint(const Pen &pen) override { mask_.draw(pen, 0, 0, ink_); }

 private:
  static constexpr float WIDEST = 1.7f, TALLEST = 0.4f;  // how far the letters may be stretched before they stop being letters
  static constexpr float AIR = 0.08f;                    // between two letters, more than print has: they are seen from aside
#if defined(USE_PSRAM) || !defined(USE_ESP32)
  static constexpr bool OUTLINES = true;
#else
  static constexpr bool OUTLINES = false;  // 23 KB of firmware such a board does not have to spare
#endif
  struct Edge { float x, y, to_x, to_y; };

  // ---- the floor ----
  // A line of the word at `v` (0 its top, 1 its foot) is seen at this share of its height...
  float down(float v) const { return (1 / (1 / far_ + (1 - 1 / far_) * v) - far_) / (1 - far_); }
  // ... and at that height the floor is this wide.
  float wide(float down) const { return far_ + (1 - far_) * down; }
  // The other way about: which line of the word lies there.
  float line(float down) const { return (1 / wide(down) - 1 / far_) / (1 - 1 / far_); }

  // ---- from the outlines ----
  // Every edge of the word as straight strokes, in the outlines' own units.
  static void outlines(const std::string &word, tessera::List<Edge> &edges) {
    if constexpr (OUTLINES) {
      const letters::Face &face = letters::WORD;
      float x = 0;
      uint32_t at = 0, before = 0;
      while (const uint32_t code = lv_text_encoded_next(word.c_str(), &at)) {
        const letters::Letter *end = face.letters + face.count;
        const letters::Letter *l = std::lower_bound(face.letters, end, code, [](const letters::Letter &a, uint32_t c) { return a.code < c; });
        if (l == end || l->code != code) return edges.clear();  // a letter it does not have: the font has it
        x += closer(before, code);
        before = code;
        for (int p = 0; p < l->parts; ++p) {
          const letters::Part &part = face.parts[l->part + p];
          const letters::Shape &shape = face.shapes[part.shape];
          for (int c = 0, from = shape.point; c < shape.contours; ++c) {
            const int to = face.ends[shape.contour + c];
            contour(face.points + from, to - from, x + part.dx, part.dy, edges);
            from = to;
          }
        }
        x += l->advance + AIR * letters::CAP;
      }
    }
  }
  static float closer(uint32_t a, uint32_t b) {
    const auto place = [](uint32_t c) { return c >= 'A' && c <= 'Z' ? int(c - 'A') : c >= 'a' && c <= 'z' ? int(c - 'a') + 26 : c >= '0' && c <= '9' ? int(c - '0') + 52 : -1; };
    const int l = place(a), r = place(b);
    return l < 0 || r < 0 ? 0 : 2 * letters::KERN[letters::KERN_LEFT[l] * letters::KERN_COLUMNS + letters::KERN_RIGHT[r]];
  }
  // One closed line of points, on the curve and beside it; between two beside it lies one on it, halfway.
  static void contour(const letters::Point *p, int n, float dx, float dy, tessera::List<Edge> &edges) {
    struct At { float x, y; };
    const auto at = [&](int i) { return At{(p[i % n].x2 >> 1) + dx, -(p[i % n].y + dy)}; };
    const auto on = [&](int i) { return (p[i % n].x2 & 1) != 0; };
    int first = 0;
    while (first < n && !on(first)) ++first;
    if (first == n) return;
    At now = at(first);
    for (int i = first + 1; i <= first + n; ++i) {
      if (on(i)) {
        const At to = at(i);
        edges.push_back({now.x, now.y, to.x, to.y});
        now = to;
        continue;
      }
      const At bend = at(i), next = at(i + 1), to = on(i + 1) ? next : At{(bend.x + next.x) / 2, (bend.y + next.y) / 2};
      constexpr int STEPS = 8;
      At last = now;
      for (int s = 1; s <= STEPS; ++s) {
        const float t = float(s) / STEPS, u = 1 - t;
        const At here = {u * u * now.x + 2 * u * t * bend.x + t * t * to.x, u * u * now.y + 2 * u * t * bend.y + t * t * to.y};
        edges.push_back({last.x, last.y, here.x, here.y});
        last = here;
      }
      now = to;
      if (on(i + 1)) ++i;
    }
  }
  float size_of(const tessera::List<Edge> &edges) {
    x1_ = y1_ = 1e6f;
    float x2 = -1e6f, y2 = -1e6f;
    for (const Edge &e : edges) x1_ = std::min(x1_, e.x), y1_ = std::min(y1_, e.y), x2 = std::max(x2, e.x), y2 = std::max(y2, e.y);
    a_ = std::max(1.0f, x2 - x1_), b_ = std::max(1.0f, y2 - y1_);
    return a_ / b_;
  }
  // Laid on the floor, and then filled line by line: between two edges that go opposite ways is letter.
  void from_outlines(tessera::List<Edge> &edges) {
    const auto lay = [&](float &x, float &y) {
      const float d = down((y - y1_) / b_);
      x = w_ * (0.5f + ((x - x1_) / a_ - 0.5f) * wide(d)), y = d * h_;
    };
    for (Edge &e : edges) lay(e.x, e.y), lay(e.to_x, e.to_y);
    uint8_t *out = mask_.open(w_, h_);
    tessera::List<float> row(size_t(w_), 0.0f);
    if (!out) return;
    struct Crossing { float x; int way; };
    std::array<Crossing, 64> cross;
    for (int y = 0; y < h_; ++y, out += w_) {
      std::fill(row.begin(), row.end(), 0.0f);
      for (int s = 0; s < LINES; ++s) {
        const float at = y + (s + 0.5f) / LINES;
        size_t n = 0;
        for (const Edge &e : edges)
          if ((e.y <= at) != (e.to_y <= at) && n < cross.size()) cross[n++] = {e.x + (e.to_x - e.x) * (at - e.y) / (e.to_y - e.y), e.to_y > e.y ? 1 : -1};
        std::sort(cross.begin(), cross.begin() + n, [](const Crossing &a, const Crossing &b) { return a.x < b.x; });
        int in = 0;  // 0 outside the letter
        for (size_t i = 0; i + 1 < n; ++i)
          if (in += cross[i].way; in) span(row.data(), cross[i].x, cross[i + 1].x);
      }
      for (int x = 0; x < w_; ++x) out[x] = uint8_t(std::min(row[x] / LINES, 1.0f) * 255 + 0.5f);
    }
  }
  static constexpr int LINES = 5;  // looked at in each row of pixels
  // From a to b on one line, the pixels at its ends for the part it covers.
  void span(float *row, float a, float b) const {
    a = std::clamp(a, 0.0f, float(w_)), b = std::clamp(b, 0.0f, float(w_));
    for (int x = int(a); x < b; ++x) row[x] += std::min(b, x + 1.0f) - std::max(a, float(x));
  }

  // ---- from the screen's own font ----
  float size_in_font(const std::string &word) {
    y1_ = 1e6f, a_ = 0;
    float foot = -1e6f;
    each_letter(word, [&](const lv_font_glyph_dsc_t &g, int x, int y) {
      a_ = std::max(a_, float(x + g.box_w)), y1_ = std::min(y1_, float(y)), foot = std::max(foot, float(y + g.box_h));
    });
    if (a_ < 1 || foot <= y1_) a_ = b_ = 1, y1_ = 0;
    else b_ = foot - y1_;
    return a_ / b_;
  }
  // Each letter with the place of its own pixels: x from the first one's ink, y from the line it stands on.
  template <class Each> static void each_letter(const std::string &word, Each each) {
    const lv_font_t *font = ui::font(Font::VALUE);
    const int air = std::lround(AIR * ui::cap_height(Font::VALUE));
    int x = 0;
    bool first = true;
    uint32_t at = 0;
    for (uint32_t code = lv_text_encoded_next(word.c_str(), &at), next; code; code = next) {
      next = lv_text_encoded_next(word.c_str(), &at);
      lv_font_glyph_dsc_t g{};
      if (!lv_font_get_glyph_dsc(font, &g, code, next)) continue;
      if (first) x = -g.ofs_x, first = false;
      if (g.box_w && g.box_h) each(g, x + g.ofs_x, -g.ofs_y - g.box_h);
      x += g.adv_w + air;
    }
  }
  // Its pixels put side by side, and for each pixel of the floor the place looked up where it lies in them.
  void from_font(const std::string &word) {
    const int sw = int(a_), sh = int(b_);
    if (sw < 2 || sh < 2) return;
    std::unique_ptr<uint8_t, void (*)(void *)> small(static_cast<uint8_t *>(roomy::allocate(size_t(sw) * sh)), roomy::release);
    if (!small) return;
    std::fill_n(small.get(), size_t(sw) * sh, uint8_t(0));
    bool whole = true;
    each_letter(word, [&](lv_font_glyph_dsc_t g, int x, int y) {
      lv_draw_buf_t *buf = whole ? lv_draw_buf_create(g.box_w, g.box_h, LV_COLOR_FORMAT_A8, LV_STRIDE_AUTO) : nullptr;
      if (!buf) return void(whole = false);
      if (lv_font_get_glyph_bitmap(&g, buf)) {
        const int stride = lv_draw_buf_width_to_stride(g.box_w, LV_COLOR_FORMAT_A8);
        for (int j = 0; j < g.box_h; ++j)
          for (int i = 0; i < g.box_w; ++i) {
            uint8_t &to = small.get()[size_t(y + j - int(y1_)) * sw + x + i];
            to = std::max(to, buf->data[j * stride + i]);
          }
      }
      lv_draw_buf_destroy(buf);
    });
    if (!whole) return;
    const auto pixel = [&](int x, int y) { return x < 0 || y < 0 || x >= sw || y >= sh ? 0.0f : small.get()[size_t(y) * sw + x] / 255.0f; };
    mask_.fill(w_, h_, [&](float px, float py) {
      const float d = py / h_, now = wide(d), x = ((px - w_ / 2.0f) / (w_ * now) + 0.5f) * a_ - 0.5f, y = line(d) * b_ - 0.5f;
      const int i = int(std::floor(x)), j = int(std::floor(y));
      const float s = x - i, t = y - j;
      const float v = (pixel(i, j) * (1 - s) + pixel(i + 1, j) * s) * (1 - t) + (pixel(i, j + 1) * (1 - s) + pixel(i + 1, j + 1) * s) * t;
      return (v - 0.5f) * std::max(1.0f, w_ * now / a_) + 0.5f;  // an enlarged edge is made as sharp again as it was
    });
  }

  void plain(const std::string &word, int w, int h) {
    Font face = Font::BODY;
    for (Font f : {Font::VALUE, Font::HEADLINE, Font::BODY_LARGE, Font::TITLE, Font::BODY})
      if (ui::text_width(word, f) <= w && ui::cap_height(f) <= h) { face = f; break; }
    if (!label_) label_ = ui::label(parent_, face);
    ui::show(label_, true);
    ui::set_font(label_, face);
    ui::set_text(label_, word);
    lv_obj_set_style_text_color(label_, ink_, 0);
    w_ = std::min(w, ui::text_width(word, face)), h_ = ui::cap_height(face);
  }

  lv_obj_t *parent_{}, *label_{};
  lv_color_t ink_{};
  float far_ = 0.5f, x1_ = 0, y1_ = 0, a_ = 1, b_ = 1;  // the far edge's share; where the flat word starts, its width and height
  int w_ = 0, h_ = 0;
  Mask mask_;
};

}  // namespace esphome::bathroom_free
