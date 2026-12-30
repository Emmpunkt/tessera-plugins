// The timer on the glass, a layout for each shape of tile. The fruit is placed first, as large as the shape allows; the words
// take what it leaves, and the number is fitted to that last.
//
//   cell      what it is, the minutes, until when; the tomato at the right
//   wide      the same words, and the four of a round on their vine
//   block     the tomato over half the tile; with the height for it, a key
//   standing  the words over the tomato
//   page      all of it: the tomato, the vine, what comes next, and the keys. The window is this too
#include "face.h"
#include "pomodoro.h"

namespace esphome::pomodoro {

// ---- The fruit ----

void Fruits::make_way() {
  for (Fruits *f = all_; f; f = f->behind_)
    if (covered(f->level)) f->whole_.drop(), f->small_.drop(), f->cut_.drop(), f->share_ = -1;
}

void Fruits::show(const Moment &m, lv_color_t ground) {
  const int chambers = m.resting() && m.total ? std::clamp((m.left * CHAMBERS + m.total - 1) / m.total, 0, CHAMBERS) : CHAMBERS;
  const bool same = share_ == m.share() && chambers_ == chambers && now_.phase == m.phase && now_.done == m.done && lv_color_eq(ground_, ground);
  now_ = m;
  if (same || covered(level)) return;
  share_ = m.share();
  chambers_ = chambers;
  ground_ = ground;
  // Worked out when a session turns into a break and back, and never in between.
  if (hero.size && m.resting()) whole_.drop(), cut_.make(WholeFruit::height(hero.size));
  if (hero.size && !m.resting()) cut_.drop(), whole_.make(hero.size);
  if (vine.size) small_.make(vine.size);
  if (cut_hangs()) cut_.make(vine.size);
  again();
}

void Fruits::paint(const Pen &pen) {
  if (hero.size && now_.resting()) cut_.draw(pen, hero.x + (hero.size - cut_.size()) / 2, hero.y, chambers_, ground_);
  else if (hero.size) whole_.draw(pen, hero.x, hero.y, share_);
  if (!vine.size) return;
  // The vine they hang on: over the ends of their stems, sagging a little between them.
  const int size = small_.size(), thick = std::max(2, size / 14);
  const lv_color_t stalk = WholeFruit::shade(ui::pigment(Hue::GREEN)), lit = lv_color_mix(ui::pigment(Hue::GREEN), stalk, 150);
  const float tip = vine.y + size * 0.035f, sag = size * 0.05f;
  float was_x = vine.x, was_y = tip + sag;
  const int turns = (ROUND * 2 - 1) * 4, wide = vine_width(size);
  for (int i = 1; i <= turns; ++i) {
    const float x = vine.x + float(wide) * i / turns, at = (x - vine.x - size * 0.55f) / step();
    const float y = tip + sag * (0.5f - 0.5f * std::cos(at * 6.2831853f));
    pen.line(was_x, was_y, x, y, thick, stalk);
    if (thick > 3) pen.line(was_x, was_y - thick * 0.2f, x, y - thick * 0.2f, thick / 2, lit);
    was_x = x, was_y = y;
  }
  for (int i = 0; i < ROUND; ++i) {
    const int x = vine.x + step() * i;
    if (cut_hangs() && i == now_.done - 1) cut_.draw(pen, x, vine.y + WholeFruit::height(size) - size, chambers_, ground_);
    else small_.draw(pen, x, vine.y, i < now_.done ? 1 : i == now_.done && !now_.resting() ? share_ : 0);
  }
}

// ---- The room ----

const char *Face::text(const char *key) const { return plugin_->text(key); }

lv_obj_t *Face::say(Font font, theme::Role role) { return ui::label(parent_, font, role); }

int Face::fruit_in(int high, int wide) { return std::min({WholeFruit::across(high), wide, WholeFruit::most()}); }

void Face::fit_number(int width, int height) {
  const std::string min = text("min");
  const Font with = ui::fit("88", width, height, min), bare = ui::fit("88", width, height);
  unit_ = ui::cap_height(bare) * 2 < ui::cap_height(with) * 3;
  number_font_ = unit_ ? with : bare;
  ui::set_value_font(number_, number_font_);
}

void Face::make(const Pomodoro *plugin, lv_obj_t *parent, int width, int height, bool page, const char *name) {
  plugin_ = plugin;
  parent_ = parent;
  w_ = width;
  h_ = height;
  window_ = !*name;
  given_name_ = name;
  shape_ = shape_of(w_, h_, page);

  fruits_.make(parent);
  fruits_.place(0, 0, w_, h_);
  const bool flat_one = shape_ == Shape::CELL || shape_ == Shape::WIDE;
  name_ = say(flat_one ? Font::BODY : Font::TITLE, flat_one ? theme::MUTED : theme::INK);
  number_ = ui::value(parent, Font::VALUE);
  if (flat_one) flat();
  else if (shape_ == Shape::BLOCK) block();
  else if (shape_ == Shape::STANDING) standing();
  else this->page();
}

void Face::flat() {
  low_ = !roomy(h_);
  int x;
  if (shape_ == Shape::WIDE) {
    const int size = std::min(WholeFruit::across(h_), w_ * (low_ ? 64 : 67) / 436), high = WholeFruit::height(size);
    x = w_ - Fruits::vine_width(size);
    fruits_.vine = {x, low_ ? h_ - high : (h_ - high) / 2, size};
  } else {
    const int size = fruit_in(h_, w_ * 45 / 100);
    x = w_ - size;
    fruits_.hero = {x, (h_ - WholeFruit::height(size)) / 2, size};
  }
  const int room = x - ui::mm(2), body = ui::cap_height(Font::BODY), gap = low_ ? ui::mm(1) + ui::px(2) : ui::mm(1) + ui::px(4);
  ui::put(name_, 0, 0, room);
  if (!low_) {
    line_ = say(Font::BODY);
    ui::put(line_, 0, ui::FOOT, room);
  }
  const int foot = low_ ? 0 : body + gap;
  fit_number(room, h_ - body - gap - foot);
  ui::put(number_, 0, h_ - foot - number_height());
}

void Face::block() {
  int size = fruit_in(h_, w_ * 52 / 100);
  // The fruit is round: beside its stem and under its belly there is room for a word that runs on.
  const int title = ui::cap_height(Font::TITLE), top = title + ui::mm(3);
  const Font small = w_ >= ui::mm(50) ? Font::BODY_LARGE : Font::BODY;
  const int quiet = ui::cap_height(small), key = std::max(ui::mm(9), ui::line_height(Font::BODY_LARGE) + ui::mm(2));
  line_ = say(small);
  const bool keyed = h_ >= ui::mm(34) && h_ - top - key - 2 * ui::mm(3) - quiet >= ui::mm(8);
  const int line = keyed ? h_ - key - ui::mm(4) - quiet : h_ - quiet;
  // A slightly smaller fruit, or the next smaller digits, where that leaves the number its "min".
  const int high = line - ui::mm(2) - top;
  Font face = ui::fit("88", w_ / 2, high);
  for (int turn = 0; turn < 2; ++turn, face = ui::fit("88", w_ / 2, ui::cap_height(face) - 1)) {
    const int left = w_ - ui::value_width("88", text("min"), face) - ui::mm(2);
    if (left * 100 < size * 80) continue;
    size = std::min(size, left);
    break;
  }
  const int x = w_ - size, room = x - ui::mm(2);
  fruits_.hero = {x, (h_ - WholeFruit::height(size)) / 2, size};
  ui::put(name_, 0, 0, x + size * 40 / 100);
  if (keyed) {
    const int across = std::min(room, ui::mm(36)), four = std::min(WholeFruit::across(key), (room - across - ui::mm(5)) * 100 / 436);
    keys_at(0, h_ - key, across, 1);
    // On a wide one the round hangs between the key and the fruit.
    if (four >= ui::mm(6)) fruits_.vine = {across + ui::mm(5), h_ - (key + WholeFruit::height(four)) / 2, four};
    ui::put(line_, 0, line, room);
    fit_number(room, high);
    ui::put(number_, 0, line - ui::mm(2) - ui::px(2) - number_height());
  } else {
    ui::put(line_, 0, ui::FOOT, x + size * 8 / 100);
    const int foot = quiet + ui::mm(2);
    fit_number(room, h_ - foot - top);
    ui::put(number_, 0, h_ - foot - number_height());
  }
}

void Face::standing() {
  ui::put(name_, 0, 0, w_);
  const int title = ui::cap_height(Font::TITLE), top = title + ui::mm(2) + ui::px(3);
  // Digits as wide as the tile, with the second line beside the first, where the fruit keeps half the width under them.
  const Font broad = ui::fit("88", w_, h_ / 2);
  if (const int left = h_ - top - ui::cap_height(broad) - ui::mm(2);
      h_ < ui::mm(52) && ui::value_width("88", "", broad) * 4 >= w_ * 3 && fruit_in(left, w_) * 100 >= w_ * 45) {
    aside_ = true, unit_ = false;
    ui::set_value_font(number_, number_font_ = broad);
    ui::put(name_, 0, 0);
    ui::put(number_, 0, title + ui::mm(2));
    line_ = say(Font::BODY);
    const int size = fruit_in(left, w_);
    fruits_.hero = {(w_ - size) / 2, h_ - WholeFruit::height(size), size};
    return;
  }
  fit_number(w_, h_ * 30 / 100);
  int y = ui::put(number_, 0, top);
  line_ = say(Font::BODY);
  y = ui::put(line_, 0, y + ui::mm(1) + ui::px(5), w_) + ui::mm(2);
  int foot = h_;
  if (h_ >= ui::mm(52)) {
    const int key = ui::mm(9);
    keys_at(0, h_ - key, w_, 1);
    foot -= key + ui::mm(3);
  }
  const int size = fruit_in(foot - y, w_), high = WholeFruit::height(size);
  fruits_.hero = {(w_ - size) / 2, keys_ ? y + (foot - y - high) / 2 : foot - high, size};
}

void Face::page() {
  // On a large glass it is read from across the room: every word a step up.
  const bool large = w_ >= ui::mm(90);
  line_ = say(large ? Font::HEADLINE : Font::BODY_LARGE);
  if (large) name_font_ = Font::HEADLINE, next_font_ = Font::BODY_LARGE, key_font_ = Font::HEADLINE;
  ui::set_font(name_, name_font_);
  if (w_ * 100 > h_ * 105) page_lying();
  else page_standing();
}

void Face::page_lying() {
  const bool wide = w_ >= ui::mm(120);
  const Font small = wide ? Font::HEADLINE : Font::BODY_LARGE;
  const int key = std::max(ui::mm(wide ? 11 : 9), ui::line_height(key_font_) + ui::mm(2)), gap = ui::mm(wide ? 6 : 3);
  const bool tight = h_ < ui::mm(34);  // the 2.8-inch: the number needs what the air can spare
  // The keys stand under the words when those are wide enough for them, else on the foot of the whole tile.
  int size = fruit_in(h_, w_ * 52 / 100);
  const bool beside = w_ - size - gap >= ui::mm(60);
  const int foot = h_ - key - ui::mm(tight ? 3 : 4);  // what stands over the keys ends here
  if (!beside) size = fruit_in(foot, w_ * 55 / 100);
  const int x = w_ - size, room = x - gap, high = WholeFruit::height(size);
  fruits_.hero = {x, ((beside ? h_ : foot) - high) / 2, size};
  keys_at(0, h_ - key, beside ? room : w_, KEYS);

  const int quiet = ui::cap_height(small), body = ui::cap_height(next_font_), top = ui::cap_height(name_font_) + ui::mm(tight ? 2 : 3);
  const int by = tight ? ui::mm(2) : ui::mm(2) + ui::px(3), under = by + quiet;
  // The vine and what comes after it, on the foot of the words, where the number leaves them their room.
  const int four = std::min(room * 100 / 436, ui::mm(wide ? 14 : 8)), vine = WholeFruit::height(four) + ui::mm(2) + body;
  const bool vines = foot - top - under - vine - ui::mm(5) >= ui::mm(9);
  // On the lowest page the second line stands beside the first, where that gives the number a larger face.
  aside_ = tight && ui::cap_height(ui::fit("88", room, foot - top, text("min"))) * 10 > ui::cap_height(ui::fit("88", room, foot - top - under, text("min"))) * 12;
  if (aside_) fit_number(room, foot - top);
  else fit_number(room, std::min(foot - top - under - (vines ? vine + ui::mm(5) : 0), h_ * 45 / 100));
  int y = ui::put(number_, 0, top);
  if (aside_) {
    ui::set_font(line_, Font::BODY);
    ui::put(name_, 0, 0);
    return;
  }
  ui::put(name_, 0, 0, x + size * 40 / 100);
  y = ui::put(line_, 0, y + by, room);
  if (!vines) return;
  next_ = say(next_font_);
  ui::put(next_, 0, foot - body, room);
  fruits_.vine = {0, foot - vine, four};
}

void Face::page_standing() {
  const int key = std::max(ui::mm(9), ui::line_height(key_font_) + ui::mm(2)), body = ui::cap_height(next_font_);
  keys_at(0, h_ - key, w_, KEYS);
  const int foot = h_ - key - ui::mm(5);
  // The words at the top, the number as wide as half the page.
  ui::put(name_, 0, 0, w_);
  fit_number(w_ * 80 / 100, h_ * 20 / 100);
  int y = ui::put(number_, 0, ui::cap_height(name_font_) + ui::mm(3));
  y = ui::put(line_, 0, y + ui::mm(2) + ui::px(3), w_) + ui::mm(3);
  // The vine over the keys, with what comes next beside it.
  const int four = std::min(ui::mm(9), w_ * 50 / 436), high = WholeFruit::height(four), from = Fruits::vine_width(four) + ui::mm(3);
  fruits_.vine = {0, foot - high, four};
  next_ = say(next_font_);
  ui::put(next_, from, foot - high + (high - body) * 60 / 100, w_ - from);
  const int room = foot - high - ui::mm(3) - y, size = fruit_in(room, w_ * 96 / 100);
  fruits_.hero = {(w_ - size) / 2, y + (room - WholeFruit::height(size)) / 2, size};
}

// ---- The keys ----

void Face::keys_at(int x, int y, int w, int most) {
  row_ = {x, y, w, h_ - y};
  keys_ = most;
  for (int i = 0; i < most; ++i) {
    block_[i] = ui::block(parent_, theme::TRACK);
    lv_obj_set_style_radius(block_[i], LV_RADIUS_CIRCLE, 0);
    ui::takes_taps(block_[i]);
    word_[i] = ui::label(block_[i], key_font_);
  }
}

void Face::paint_keys(const Moment &m) {
  if (!keys_) return;
  // In the order they are given up when the row is narrow: the main one stays, at the right, where the thumb is.
  struct Offer { Key key; const char *word; } offer[KEYS];
  int n = 0;
  const bool calls = !m.runs();
  offer[n++] = {Key::MAIN, m.phase == Phase::READY ? "start" : m.paused ? "go_on" : "pause"};
  if (m.phase == Phase::FOCUS) offer[n++] = {Key::STOP, "stop"}, offer[n++] = {Key::REST, "break_now"};
  else if (m.resting()) offer[n++] = {Key::SKIP, "skip"};
  else if (m.done) offer[n++] = {Key::OVER, "start_over"};
  n = std::min(n, keys_);
  const int gap = ui::mm(2);
  int wide = row_.w;
  Font font = key_font_;
  const auto fits = [&](Font f) {
    for (int i = 0; i < n; ++i)
      if (ui::text_width(text(offer[i].word), f) + ui::mm(2) > wide) return false;
    return true;
  };
  for (; n > 1; --n) {
    wide = (row_.w - gap * (n - 1)) / n;
    font = key_font_;
    if (fits(font)) break;
    font = Font::BODY;
    if (fits(font)) break;
  }
  if (n == 1) wide = row_.w, font = key_font_;
  for (int i = 0; i < keys_; ++i) {
    ui::show(block_[i], i < n);
    key_[i] = i < n ? offer[i].key : Key::NONE;
    if (i >= n) continue;
    // The main one on the right edge, the others from the left.
    const int x = i == 0 ? row_.x + row_.w - wide : row_.x + (wide + gap) * (i - 1);
    spot_[i] = {x, row_.y, wide, row_.h};
    lv_obj_set_pos(block_[i], x, row_.y);
    lv_obj_set_size(block_[i], wide, row_.h);
    const char *word = text(offer[i].word);
    ui::set_font(word_[i], font);
    ui::set_text(word_[i], word);
    ui::put(word_[i], (wide - ui::text_width(word, font)) / 2, (row_.h - ui::cap_height(font)) / 2);
    // It is loud when the timer waits for a hand, and quiet while it runs.
    const int8_t loud = i == 0 && calls;
    if (looked_ && loud_[i] == loud) continue;
    loud_[i] = loud;
    ui::set_fill(block_[i], tessera::Tone::NORMAL, theme::TRACK);
    ui::set_color(word_[i], loud ? theme::ON_ACCENT : theme::INK);
    if (loud) lv_obj_set_style_bg_color(block_[i], lv_color_darken(WholeFruit::skin(1), 20), 0);
  }
}

Key Face::touched(tessera::Point at) const {
  const int slack = ui::mm(1);
  for (int i = 0; i < keys_; ++i)
    if (key_[i] != Key::NONE && at.x >= spot_[i].x - slack && at.x < spot_[i].x + spot_[i].w + slack && at.y >= spot_[i].y - slack) return key_[i];
  return Key::NONE;
}

// ---- The words ----

void Face::words(const Moment &m, const Rhythm &rhythm, uint32_t epoch) {
  const bool ready = m.phase == Phase::READY;
  // Until when; a second more or less between two clocks does not change it.
  if (!m.runs() || !epoch) until_ = 0;
  else if (const uint32_t end = epoch + m.left; !until_ || end > until_ + 2 || end + 2 < until_) until_ = end;

  const std::string off = tessera::format(text("then"), m.done + 1 >= ROUND && !m.resting() ? rhythm.long_rest : rhythm.rest);
  std::string title = text(m.phase == Phase::REST ? "break" : m.phase == Phase::LONG_REST ? "long_break" : "focus"), line;
  if (m.paused) title = text("paused");
  if (ready) title = m.done ? text("rested") : roomy::plain(given_name_);
  if (until_) line = tessera::fill(text("until"), "time", tessera::clock_text(until_));
  if (!keys_) {  // a tap sets it going
    if (ready) line = text("tap_start");
    else if (m.paused) line = text("tap_on");
  } else if (ready) {
    line = next_ ? text("when_ready") : off;
    if (window_ && !m.done) title = line, line = off;
  } else if (m.paused) {
    line = tessera::format(text("so_far"), (m.total - m.left) / 60);
  }
  // The lowest cell has one line for both: what it is while it runs, what to do when it stands.
  if (low_ && !m.runs()) title = line;
  ui::set_text(name_, title);
  if (line_) ui::set_text(line_, line);
  if (aside_) {
    const int from = ui::text_width(title, Font::TITLE) + ui::mm(2);
    const int end = shape_ == Shape::STANDING ? w_ : w_ - fruits_.hero.size * 60 / 100;
    ui::put(line_, from, ui::cap_height(Font::TITLE) - ui::cap_height(Font::BODY), end - from);
  }
  if (next_) {
    std::string after = off;
    if (m.phase == Phase::LONG_REST) after = text("all_done");
    else if (m.phase == Phase::REST || (ready && m.done)) after = counted(text("next"), m.done + 1);
    else if (ready) after = tessera::fill(text("four"), "of", std::to_string(ROUND));
    ui::set_text(next_, after);
  }
}

void Face::show(const Moment &m, const Rhythm &rhythm, uint32_t epoch, lv_color_t ground) {
  fruits_.show(m, ground);
  words(m, rhythm, epoch);
  // Whole minutes; only the last one counts its seconds.
  const bool ready = m.phase == Phase::READY, seconds = !ready && m.left < 60;
  const int number = ready ? rhythm.focus : seconds ? m.left : (m.left + 59) / 60;
  ui::set_value(number_, std::to_string(number), unit_ || seconds ? text(seconds ? "sec" : "min") : "");
  ui::set_color(number_, m.paused ? theme::MUTED : theme::INK);
  paint_keys(m);
  looked_ = true;
}

}  // namespace esphome::pomodoro
