// Where everything stands, for each shape of room, and what a finger does there. The order is always the same: the time left, when that
// is, how much of it is left, the keys.
#include "face.h"
#include <cmath>
#include "esphome/core/hal.h"

namespace esphome::kitchen_timer {

// ---- The room ----

void Face::make(KitchenTimer *plugin, lv_obj_t *parent, int w, int h, int rows, bool full) {
  plugin_ = plugin, room_ = parent, gap_ = std::max(ui::px(5), std::min(ui::mm(2), h * 5 / 100));
  if (full && h >= ui::mm(40)) round(w, h);
  else if (rows == 1 || h < ui::mm(15)) strip(w, h);
  else block(w, h);
  for (auto &k : key_)
    if (keys_.w) k.make(room_);
  if (other_box_.w) other_.make(room_);
}

void Face::strip(int w, int h) {
  int wide = w;
  if (w >= ui::mm(36)) {
    const int high = std::min(h, ui::mm(10)), air = std::min(high / 3, ui::mm(3));
    // One key says what is done most; the window has the others. A long tile has room for all.
    slots_ = w >= ui::mm(60) ? 3 : 1;
    int key = 0;
    for (const char *word : {"start", "pause", "resume", "stop"}) key = std::max(key, ui::text_width(plugin_->text(word), Font::BODY_LARGE) + 2 * air + 2);
    const int all = slots_ == 3 ? w * 58 / 100 : std::min(key, w * 45 / 100);
    keys_ = {w - all, (h - high) / 2, all, high};
    wide = w - all - ui::mm(3);
  }
  const int small = std::max(ui::cap_height(Font::BODY), h * 16 / 100), gap = std::max(ui::mm(1), h * 14 / 100);
  digits_.make(room_, wide * 98 / 100, (h - small - gap) * 84 / 100);
  ready_.make(room_, theme::INK);
  words_ = ui::label(room_, Font::BODY, theme::INK);
  const int cap = digits_.cap(), y = (h - cap - gap - small) / 2;
  time_ = {0, y, wide, cap};
  words_box_ = {0, y + cap + gap, wide, small};
}

void Face::block(int w, int h) {
  const bool beside = h < ui::mm(24) && w >= ui::mm(45), column = w >= ui::mm(45);
  const int keys = std::clamp(h * 26 / 100, ui::mm(7), ui::mm(10)), top = h - keys - (beside ? ui::px(3) : gap_);
  keys_ = {0, h - keys, w, keys};
  thick_ = std::clamp(h * 5 / 100, ui::px(8), ui::mm(2));
  const int small = beside ? 0 : std::max(ui::cap_height(Font::BODY), std::min(ui::cap_height(Font::HEADLINE), h * 8 / 100));
  const int gap = std::max(ui::px(6), h * 5 / 100), foot = beside ? ui::px(3) : 0, room = top - foot - thick_ - gap - (small ? small + gap : 0);

  grip_ = lay(ui::block(room_, theme::CARD), {0, 0, w, top});
  lv_obj_set_style_bg_opa(grip_, LV_OPA_TRANSP, 0);
  lv_obj_set_style_radius(grip_, 0, 0);
  ui::takes_drag(grip_, tessera::Drags::ACROSS);
  digits_.make(grip_, column ? w * (beside ? 50 : 62) / 100 : w, room - ui::px(1));
  ready_.make(grip_, theme::INK);
  const int cap = digits_.cap(), over = std::max(0, room - cap) / (small ? 3 : 2);
  int y = over;
  const int past = std::max(digits_.widest(), w * 40 / 100) + ui::mm(3);
  time_ = {0, y, digits_.widest(), cap};
  words_ = ui::label(grip_, Font::BODY, theme::INK);
  if (beside) {
    const int body = ui::cap_height(Font::BODY);
    words_box_ = {past, y, w - past, body};
    aside_ = ui::label(grip_, Font::BODY, theme::MUTED);
    aside_box_ = {past, y + cap - body, w - past, body};
  } else {
    y += cap + gap + over;
    words_box_ = {0, y, column ? past - ui::mm(3) : w, small};
    if (column) other_box_ = {past, time_.y, w - past, std::min(cap, ui::mm(10))};
  }
  line_box_ = {0, top - foot - thick_, w, thick_};
  line_ = lay(ui::level(grip_, Hue::BLUE), line_box_);
  knob_ = ui::block(grip_, theme::KNOB);
  lv_obj_set_style_radius(knob_, LV_RADIUS_CIRCLE, 0);
}

void Face::round(int w, int h) {
  gap_ = ui::mm(2);
  int size, x = 0;
  if (w * 10 >= h * 11) {
    // The ring and the keys beside it, spread over the whole width.
    const int least = ui::mm(20), between = w >= ui::mm(110) ? ui::mm(12) : ui::mm(4);
    size = std::min({h, w - least - between, w * 56 / 100 + (w < ui::mm(110) ? w * 8 / 100 : 0)});
    x = w >= ui::mm(110) ? ui::mm(6) : 0;
    const int right = x + size + between;
    keys_ = {right, 0, w - right - x, h};
    other_box_ = {0, 0, 1, 1};  // it stands in the row of keys
    way_ = STACK;
    time_.y = (h - size) / 2;
  } else {
    const int key = ui::mm(10);
    size = std::min(w, h - 2 * key - gap_ - ui::mm(5));
    x = (w - size) / 2;
    time_.y = (h - size - ui::mm(5) - 2 * key - gap_) / 2;
    keys_ = {0, time_.y + size + ui::mm(5), w, key};
    other_box_ = {0, keys_.y + key + gap_, w, key};
    way_ = TWO_ROWS;
  }
  thick_ = std::max(ui::mm(2), size * 5 / 100);
  grip_ = lay(ui::block(room_, theme::CARD), {x, time_.y, size, size});
  lv_obj_set_style_bg_opa(grip_, LV_OPA_TRANSP, 0);
  lv_obj_set_style_radius(grip_, LV_RADIUS_CIRCLE, 0);
  ui::takes_drag(grip_);
  tessera::RingLook look;
  look.whole = true, look.width = thick_;
  ring_ = lay(ui::ring(grip_, Hue::BLUE, look), line_box_ = {0, 0, size, size});
  knob_ = ui::block(grip_, theme::KNOB);
  lv_obj_set_style_radius(knob_, LV_RADIUS_CIRCLE, 0);
  const int inner = size - 2 * thick_;
  digits_.make(grip_, inner * 82 / 100, inner * 30 / 100);
  ready_.make(grip_, theme::INK);
  words_ = ui::label(grip_, Font::BODY, theme::INK);
  centred_ = true;
  const int cap = digits_.cap(), small = std::clamp(inner * 7 / 100, ui::cap_height(Font::BODY_LARGE), ui::cap_height(Font::VALUE)), gap = inner * 8 / 100;
  time_ = {size / 2, size / 2 - cap / 2 - inner * 2 / 100, inner * 82 / 100, cap};
  words_box_ = {size / 2 - inner * 38 / 100, time_.y + cap + gap, inner * 76 / 100, small};
}

// ---- What it says ----

void Face::show() {
  Moment all[TIMERS];
  for (int i = 0; i < TIMERS; ++i) all[i] = plugin_->at(i);
  show(all);
}

void Face::show(const Moment (&timers)[TIMERS]) {
  // The one that is done soonest. Whoever looks at the other keeps seeing that for a while.
  if (chosen_ && !held_ && millis() - touched_ > 20000) chosen_ = false;
  if (!held_ && !chosen_) {
    which_ = 0;
    for (int i = 1; i < TIMERS; ++i)
      if (sooner(timers[i], timers[which_])) which_ = i;
  }
  const Moment &m = timers[which_];
  const bool turning = held_ && moved_, done = m.state == State::DONE && !turning, rest = m.state == State::REST && !turning;
  const uint32_t clock = tessera::epoch();
  const int left = turning ? minutes_at(step_) * 60 : rest ? plugin_->usual() * 60 : std::max(0, m.left);

  digits_.show(!done), ready_.show(done);
  if (done) {
    ready_.fit(plugin_->text("ready"), time_.w, time_.h * 2, time_.h);
    ready_.put(centred_ ? time_.x - ready_.width() / 2 : time_.x, time_.y + time_.h - ready_.rise());
  } else {
    digits_.put(left, time_.x, time_.y, centred_);
  }

  std::string words;
  if (turning) words = !left ? std::string(plugin_->text("off")) : clock ? tessera::fill(plugin_->text("ready_at"), "time", tessera::clock_text(clock + left)) : std::string();
  else if (done) words = plugin_->since(m);
  else if (rest) words = plugin_->text(ring_ ? "tap_turn" : grip_ ? "tap_slide" : "tap");
  else if (m.state == State::PAUSED) words = plugin_->text("paused");
  else words = clock ? tessera::fill(plugin_->text("ready_at"), "time", tessera::clock_text(clock + left)) : plugin_->name(m);
  const Font font = fitting(words, words_box_.w, words_box_.h);
  ui::set_font(words_, font);
  ui::set_text(words_, words);
  ui::set_color(words_, rest ? theme::MUTED : theme::INK);
  const int wide = std::min(ui::text_width(words, font) + 2, words_box_.w);
  ui::put(words_, centred_ ? words_box_.x + (words_box_.w - wide) / 2 : words_box_.x, words_box_.y + words_box_.h - ui::cap_height(font), wide);

  if (turning || rest) scale(turning ? step_ : step_of(plugin_->usual()), NAN);
  else scale(0, done ? 0 : std::min(1.0f, float(m.left) / std::max(1, m.total)));

  if (keys_.w) keys(m, timers[1 - which_]);
  if (aside_) {
    const Moment &other = timers[1 - which_];
    ui::set_text(aside_, other.state != State::REST ? plugin_->name(other) + "  " + to_go(other) : rest ? std::string() : "+ " + std::string(plugin_->text("second")));
    ui::put(aside_, aside_box_.x, aside_box_.y, aside_box_.w);
  }
}

std::string Face::to_go(const Moment &other) const {
  if (other.state == State::DONE) return plugin_->text("ready");
  char text[12];
  snprintf(text, sizeof text, "%d:%02d", other.left / 60, other.left % 60);
  return text;
}

// The same places always: the minutes at rest, then what may be done with a timer that runs. The other timer, or the way to start one,
// stands after them.
void Face::keys(const Moment &m, const Moment &other) {
  const bool rest = m.state == State::REST;
  Word words[KEYS + 1];
  int count = 0;
  if (slots_ == 1) {
    words[count++] = {plugin_->text(rest ? "start" : m.state == State::DONE ? "stop" : m.state == State::PAUSED ? "resume" : "pause"), "",
                      m.state == State::PAUSED || rest ? 0xF040Au : m.state == State::DONE ? 0xF04DBu : 0xF03E4u, m.state == State::RUNS ? theme::TRACK : theme::ACCENT};
  } else if (rest) {
    for (int i = 0; i < (way_ == TWO_ROWS && other.state == State::REST ? KEYS : 3); ++i) words[count++] = {tessera::format(plugin_->text("n_min"), MINUTES[i]), std::to_string(MINUTES[i])};
  } else {
    if (m.state == State::DONE) words[count++] = {plugin_->text("more"), plugin_->text("more_brief")};
    else if (m.state == State::PAUSED) words[count++] = {plugin_->text("resume"), "", 0xF040A, theme::ACCENT};
    else words[count++] = {plugin_->text("pause"), "", 0xF03E4};
    words[count++] = {plugin_->text("stop"), m.state == State::DONE ? plugin_->text("stop") : "", 0xF04DB, m.state == State::DONE ? theme::ACCENT : theme::TRACK};
  }
  const bool second = other_.made() && (!rest || other.state != State::REST);
  const std::string beside = other.state == State::REST ? std::string(plugin_->text("second")) : plugin_->name(other) + "  " + to_go(other);

  const int each = way_ == TWO_ROWS && rest ? 3 : count, wide = (keys_.w - (each - 1) * gap_) / each;
  Box boxes[KEYS + 1];
  if (way_ == STACK) {
    const int all = count + second, high = std::min((keys_.h - (all - 1) * gap_) / all, ui::mm(12)), y = (keys_.h - all * high - (all - 1) * gap_) / 2;
    for (int i = 0; i <= count; ++i) boxes[i] = {keys_.x, y + i * (high + gap_), keys_.w, high};
    other_box_ = boxes[count];
  } else {
    for (int i = 0; i < count; ++i) boxes[i] = {keys_.x + i % each * (wide + gap_), keys_.y + i / each * (keys_.h + gap_), wide, keys_.h};
  }
  const Font most = ring_ && keys_.w >= ui::mm(60) ? Font::HEADLINE : Font::BODY_LARGE;
  row(key_, boxes, words, count, most);
  for (int i = count; i < KEYS; ++i) key_[i].hide();
  if (!other_.made()) return;
  // Where the name does not fit the time says enough.
  const int room = other_box_.w - 2 * std::min(other_box_.h / 3, ui::mm(3));
  if (second) other_.show(other_box_, other.state != State::REST && ui::text_width(beside, Font::BODY) > room ? to_go(other) : beside, theme::TRACK, other.state == State::REST ? 0xF0415 : 0, most);
  else other_.hide();
}

// How much is left, or where on the scale a finger is.
void Face::scale(int step, float share) {
  if (std::isnan(share)) share = float(step) / STEPS;
  if (ring_) {
    ui::set_ring(ring_, share);
    const float angle = share * 6.2831853f, r = (line_box_.w - thick_) / 2.0f, middle = line_box_.w / 2.0f;
    const int size = thick_ * 62 / 100;
    lay(knob_, {int(std::lround(middle + std::sin(angle) * r - size / 2.0f)), int(std::lround(middle - std::cos(angle) * r - size / 2.0f)), size, size});
  } else if (line_) {
    ui::set_level(line_, share);
    if (!knob_) return;
    const int size = thick_ * 62 / 100, rim = (thick_ - size) / 2;
    lay(knob_, {std::clamp(int(share * line_box_.w) - size - rim, rim, line_box_.w - size - rim), line_box_.y + rim, size, size});
  }
}

// ---- What a finger does ----

void Face::press(int key) {
  const State state = plugin_->at(which_).state;
  chosen_ = true, touched_ = millis();
  if (state == State::REST) return plugin_->start(which_, slots_ == 1 ? plugin_->usual() : MINUTES[key]);
  if (key || (slots_ == 1 && state == State::DONE)) return plugin_->stop(which_);
  state == State::DONE ? plugin_->more(which_) : plugin_->pause(which_);
}

bool Face::tap(tessera::Point at) {
  for (int i = 0; i < KEYS; ++i)
    if (key_[i].hit(at)) return press(i), true;
  if (other_.hit(at)) return which_ = 1 - which_, chosen_ = true, touched_ = millis(), true;
  const State state = plugin_->at(which_).state;
  if (state == State::REST && !grip_) return plugin_->start(which_, plugin_->usual()), true;
  if (state == State::DONE) return plugin_->stop(which_), true;
  return false;
}

bool Face::drag(const tessera::Drag &drag) {
  using tessera::Drag;
  const Moment m = plugin_->at(which_);
  const int size = lv_obj_get_width(grip_), middle = size / 2;
  const float x = drag.at.x - middle, y = drag.at.y - middle, angle = std::atan2(x, -y) * 57.29578f;
  if (drag.phase == Drag::DOWN) {
    held_ = true, moved_ = false, last_ = angle;
    from_ = step_ = m.state == State::REST ? step_of(plugin_->usual()) : m.left > 0 ? std::max(1, step_of((m.left + 30) / 60)) : 0;
    turned_ = 0;
    return true;
  }
  if (!held_) return true;
  if (drag.phase == Drag::LOST) return held_ = false, true;
  if (drag.phase == Drag::UP && !drag.moved) {
    held_ = false;
    if (aside_ && drag.at.x >= aside_box_.x && (plugin_->at(1 - which_).state != State::REST || m.state != State::REST)) return which_ = 1 - which_, chosen_ = true, touched_ = millis(), true;
    if (m.state == State::REST) return plugin_->start(which_, plugin_->usual()), true;
    if (m.state == State::DONE) return plugin_->stop(which_), true;
    return false;
  }
  moved_ = true;
  if (ring_) {
    // The way round, added up. Over the middle a finger has no angle.
    float by = angle - last_;
    if (by > 180) by -= 360;
    if (by < -180) by += 360;
    last_ = angle;
    if (x * x + y * y > ui::mm(4) * ui::mm(4)) turned_ = std::clamp(turned_ + by / 360 * STEPS, float(-from_), float(STEPS - from_));
  } else {
    turned_ = float(drag.at.x - drag.from.x) / std::max(float(size) / STEPS, float(ui::mm(1)) * 1.3f);
  }
  step_ = std::clamp(from_ + int(std::lround(turned_)), 0, STEPS);
  if (drag.phase == Drag::MOVE) return ui::detent(drag, step_ % 10, -5, 14), true;  // a click for every step
  held_ = moved_ = false;
  if (step_ == from_) return true;
  chosen_ = true, touched_ = millis();
  plugin_->start(which_, minutes_at(step_));
  return true;
}

}  // namespace esphome::kitchen_timer
