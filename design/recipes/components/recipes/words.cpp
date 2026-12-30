// The letters are the picture: tonight's dinner, a joke, a proverb, the word of the day. One word of the sentence is as large
// as the tile, the rest leads into it and out of it in equal lines, and who or when stands on the foot. To make it yours,
// change the texts alone: `before`, `word` and `after` are the sentence (the first and the last may be empty).
//
//   stacked  the sentence from the top down, its word over the whole width; who and where on the foot
//   beside   a flat tile has two sides: the word on one, the words on the other, in the order they are read
//   alone    no room for the sentence: the word and who
//
// Which of the three, and in what size, comes from what fits, never from a cell count: every text sets its own page.
#include "pen.h"
#include "recipes.h"

namespace esphome::recipes {

class Words : public tessera::Tile {
 public:
  explicit Words(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    top_ = ui::large() ? 0 : 2;  // a small screen's card has less margin over its words than beside them
    w_ = c.width, h_ = c.height - 2 * top_;
    hero_.make(c.parent);
    hero_.tint(Hue::PINK, Hue::RED);
    for (auto &l : words_) l = ui::text(c.parent, Font::BODY);
    who_ = ui::label(c.parent, Font::BODY);
    where_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  }
  void on_state(JsonObjectConst data) override {
    // Without a word in its data it says the one of translations/. A plugin that waits for its word says so here instead.
    const auto text = [&](const char *key) { return std::string(data["word"].isNull() ? plugin_->text(key) : data[key] | ""); };
    lay({text("before"), text("word"), text("after"), text("who"), text("where")});
  }
  void on_theme() override { hero_.again(); }

 private:
  struct Say { std::string before, word, after, who, where; };
  struct Lines { std::string text; int n = 0, w = 0; };  // a text broken into n lines; none where it does not fit
  static constexpr Font SIZES[] = {Font::VALUE, Font::HEADLINE, Font::BODY_LARGE, Font::BODY};
  static int cap(Font f) { return ui::cap_height(f); }
  static int pitch(Font f) { return cap(f) * 162 / 100; }  // from line to line
  static int gap(Font f) { return std::max(ui::mm(1) + ui::px(3), cap(f) * 8 / 10); }
  static int high(const Lines &l, Font f) { return cap(f) + (l.n - 1) * pitch(f); }

  void lay(const Say &s) {
    const bool page = h_ >= ui::mm(48) && w_ >= ui::mm(50), flat = h_ < ui::mm(26) && w_ * 10 > h_ * 33;
    const Font quiet = page && w_ >= ui::mm(110) ? Font::HEADLINE : page || (w_ >= ui::mm(38) && h_ >= ui::mm(26)) ? Font::BODY_LARGE : Font::BODY;
    for (auto *l : words_) ui::show(l, false);
    for (auto *l : {who_, where_}) ui::set_font(l, quiet);
    ui::set_text(who_, s.who);
    ui::set_text(where_, s.where);
    // Who and where on one line, or under each other, or who alone.
    const int foot = h_ - cap(quiet), who = std::min(w_, ui::text_width(s.who, quiet) + 1), where = ui::text_width(s.where, quiet) + 1;
    const bool row = !flat && who + ui::mm(6) + where <= w_, two = !row && where <= w_ && h_ >= ui::mm(30);
    const int first = two ? foot - cap(quiet) - ui::mm(1) - ui::px(4) : foot, over = first - ui::mm(1) - ui::px(3);
    ui::show(where_, row || two);
    ui::put(where_, row ? w_ - where : 0, top_ + foot, where);
    ui::put(who_, 0, top_ + first, who);
    if (flat && beside(s, foot, who)) return;
    if (stacked(s, first - std::max(cap(quiet) * 12 / 10, std::min(ui::mm(4) + ui::px(6), h_ * 14 / 100)), quiet)) return;
    // Alone: over who, or as high as a flat tile with who at the other side, whichever leaves it larger.
    const int left = w_ - who - ui::mm(3);
    hero_.cut(1);
    if (flat && hero_cap(s.word, left, h_) > hero_cap(s.word, w_, over)) {
      ui::put(who_, w_ - who, top_ + foot, who);
      return stand(s.word, 0, left, h_);
    }
    hero_.fit(s.word, w_, over);
    const int rest = over - hero_.rise() - hero_.tail();
    hero_.put(0, top_ + (rest * 100 > h_ * 18 ? rest - ui::px(2) : 0));
  }

  // The largest words that leave the word well above them; a standing tile has height over, so there they may come closer.
  bool stacked(const Say &s, int room, Font least) {
    const auto under = [](const Lines &l, Font f) { return l.n ? gap(f) + high(l, f) + cap(f) / 2 : 0; };  // and some air over who
    Font size = least;
    Lines in, out;
    int bare = -1, y = 0;  // the height it leaves, and where the word begins
    for (float times : {2.3f, 1.6f}) {
      if (bare >= 0 && (bare < h_ * 16 / 100 || w_ > h_)) break;
      for (Font f : SIZES) {
        const Lines a = broken(s.before, f, w_), b = broken(s.after, f, w_);
        if (cap(f) < cap(least) || a.text.empty() != s.before.empty() || b.text.empty() != s.after.empty()) continue;
        const int from = a.n ? high(a, f) + gap(f) : 0, left = room - from - under(b, f);
        const float large = hero_cap(s.word, w_, left);
        if (large < cap(f) * times) continue;
        size = f, in = a, out = b, y = from, bare = left - int(large);
        break;
      }
    }
    if (bare < 0) return false;
    const int free = room - y - under(out, size);
    hero_.cut(1);
    hero_.fit(s.word, w_, free);
    // As wide as the tile and still height left: the same width in taller letters, as a poster does it.
    if (const int high = hero_.rise() + hero_.tail(); (free - high) * 100 > h_ * 18) {
      hero_.cut(std::max(0.75f, high / float(free)));
      hero_.fit(s.word, w_, free);
    }
    // Where even that leaves height, the sentence stands on the foot, as on a poster: a hole over
    // it is quiet, one in its middle or under it looks forgotten.
    const int rest = room - y - hero_.rise() - hero_.tail() - under(out, size), down = rest * 100 > h_ * 18 ? rest : 0;
    y += down;
    hero_.put(0, top_ + y);
    if (in.n) put(words_[0], in, size, 0, down);
    if (out.n) put(words_[1], out, size, 0, y + hero_.rise() + hero_.tail() + gap(size));
    return true;
  }

  // The last word of a sentence takes the right side. With words after it the word stands left, what comes before over it.
  bool beside(const Say &s, int foot, int who) {
    hero_.cut(1);
    const bool last = s.after.empty();
    for (float times : {2.0f, 1.4f})
      for (Font f : SIZES) {
        const int room = foot - gap(f), over = last || s.before.empty() ? 0 : cap(f) + gap(f);
        const Lines l = room < cap(f) ? Lines{} : broken(last ? s.before : s.after, f, w_ * 6 / 10, 1 + (room - cap(f)) / pitch(f), who);
        const int side = std::max(l.w, who), left = w_ - side - ui::mm(3), x = last ? 0 : w_ - side;
        if (!l.n || (over && ui::text_width(s.before, f) >= left) || hero_cap(s.word, left, h_ - over) < cap(f) * times) continue;
        put(words_[1], l, f, x, 0);
        if (over) put(words_[0], {s.before, 1, left}, f, 0, 0);
        ui::put(who_, x, top_ + foot, who);
        stand(s.word, last ? w_ : 0, left, h_ - over);
        return true;
      }
    return false;
  }

  // The word on the tile's foot, from the left edge or, with `x` at the right one, up to that.
  void stand(const std::string &word, int x, int w, int h) {
    hero_.fit(word, w, h);
    hero_.put(x ? x - hero_.width() : 0, top_ + h_ - hero_.rise() - hero_.tail());
  }
  // About how high the word's capitals get in this room: asked for every size, where fit() would draw it each time.
  static float hero_cap(const std::string &word, int w, int h) {
    const float c = cap(Font::VALUE), wide = ui::text_width(word, Font::VALUE), all = word.find_first_of("gjpqy,") < word.size() ? c * 1.3f : c;
    return c * std::min({w / wide, h / all, std::sqrt(Mask::most() / (wide * all)) * 0.9f});
  }

  // In at most `most` lines (0: as few as the width takes), as equal as they get: no last line of one short word.
  static Lines broken(const std::string &text, Font f, int w, int most = 0, int least = 0) {
    Lines best = wrapped(text, f, w);
    if (!most) most = best.n;
    if (best.n > most) return {};
    for (Lines l = best; l.n && l.n <= most && w >= least; l = wrapped(text, f, w -= w / 40 + 1)) best = l;
    return best;
  }
  static Lines wrapped(const std::string &text, Font f, int w) {
    Lines l;
    for (size_t at = 0, end, start = 0; at < text.size(); at = end + 1) {
      end = std::min(text.find(' ', at), text.size());
      const std::string word = text.substr(at, end - at);
      if (ui::text_width(word, f) >= w) return {};
      const bool on = l.n && ui::text_width(l.text.substr(start) + " " + word, f) < w;
      if (l.n) l.text += on ? ' ' : '\n';
      if (!on) start = l.text.size(), ++l.n;
      l.text += word;
      l.w = std::max(l.w, ui::text_width(l.text.substr(start), f) + 1);
    }
    return l;
  }
  // The capitals of its first line at `y`.
  void put(lv_obj_t *label, const Lines &l, Font f, int x, int y) {
    ui::show(label, true);
    ui::set_font(label, f);
    lv_obj_set_style_text_line_space(label, pitch(f) - ui::line_height(f), 0);
    lv_obj_set_size(label, l.w, ui::line_height(f) + (l.n - 1) * pitch(f));
    ui::set_text(label, l.text);
    lv_obj_set_pos(label, x, top_ + y - ui::cap_top(f));
  }

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0, top_ = 0;
  BigWord hero_;
  lv_obj_t *words_[2]{}, *who_{}, *where_{};
};

tessera::Tile *words(const tessera::Plugin *plugin) { return new Words(plugin); }

}  // namespace esphome::recipes
