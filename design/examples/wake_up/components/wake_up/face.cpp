// Where everything stands, for each shape of room, and what a finger does there. The order is always the same: the time, how long
// that is from now, the days.
#include "face.h"
#include "esphome/core/hal.h"

namespace esphome::wake_up {

namespace {
constexpr const char *LETTERS[] = {"mon_1", "tue_1", "wed_1", "thu_1", "fri_1", "sat_1", "sun_1"};
constexpr int A_STEP = 5;  // minutes

// "07:00" or "7:00 AM" in its parts.
struct Clock { std::string hour, minute, half; };
Clock parts(const std::string &time) {
  Clock c;
  const size_t colon = time.find_first_of(":."), space = time.find(' ');
  c.hour = time.substr(0, colon);
  if (colon != std::string::npos) c.minute = time.substr(colon + 1, space == std::string::npos ? space : space - colon - 1);
  if (space != std::string::npos) c.half = time.substr(space + 1);
  return c;
}
// `minute` of the day after so many steps of the hours' wheel (0) or the minutes' (1). Minutes go round without taking the hour along.
int stepped(int minute, int wheel, int steps) {
  if (!wheel) return ((minute / 60 + steps) % 24 + 24) % 24 * 60 + minute % 60;
  int m = minute % 60;
  // From a time between two steps (07:12, set elsewhere) the first step goes to the nearest one on that side.
  if (m % A_STEP && steps) m += steps > 0 ? -(m % A_STEP) : A_STEP - m % A_STEP;
  return minute / 60 * 60 + ((m + steps * A_STEP) % 60 + 60) % 60;
}
}  // namespace

// ---- The room ----

void Face::make(WakeUp *plugin, lv_obj_t *parent, int w, int h, Kind kind, int rows) {
  plugin_ = plugin, room_ = parent, full_ = kind != TILE && h >= ui::mm(40);
  const int gap = ui::mm(2);
  if (full_ && w >= ui::mm(110)) {
    const int left = w * 56 / 100, between = ui::mm(8);
    tall({0, 0, left - between / 2, h});
    const int x = left + between / 2;
    others({x, top_, w - x, MOST * ui::mm(14)});
    const int high = 3 * ui::mm(9) + 2 * ui::mm(3);
    extras({x, foot_ - high, w - x, high});
  } else if (full_ && h >= ui::mm(70)) {
    const int list = MOST * ui::mm(10);
    tall({0, 0, w, h - list - 2 * gap});
    others({0, h - list, w, list});
  } else if (full_) {
    const int row = ui::mm(8), rest = h - row - 2 * gap;
    chips({0, 0, w, row});
    tall({0, h - rest, w, rest});
  } else if (kind == WINDOW) {
    const int row = ui::mm(7), rest = h - row - ui::px(6);
    chips({0, 0, w, row});
    flat({0, h - rest, w, rest}, true);
  } else if (rows == 1 || h < ui::mm(15) || (w < ui::mm(40) && h < ui::mm(24))) {
    bare({0, 0, w, h});
  } else if (h < ui::mm(24)) {
    flat({0, 0, w, h}, false);
  } else {
    tall({0, 0, w, h});
  }
}

void Face::bare(const Box &b) {
  const int gap = std::max(ui::mm(1), b.h * 13 / 100), high = Switch::height();
  has_switch_ = b.w >= ui::mm(36) || b.h >= ui::mm(15);
  const bool beside = b.w >= ui::mm(36), foot = has_switch_ && !beside;
  const int wide = beside ? b.w - Switch::width() - ui::mm(3) : b.w, room = b.h - (foot ? high + gap : 0);
  left_cap_ = std::max(ui::cap_height(Font::BODY), room * 17 / 100);
  left_ = ui::label(room_, Font::BODY, theme::INK);
  time_.make(room_, theme::INK);
  time_.fit("20:00", wide * 96 / 100, room - left_cap_ - gap, room * 62 / 100);
  const int cap = time_.cap(), top = b.y + (room - cap - gap - left_cap_) / 2;
  time_box_ = {b.x, top, wide, cap};
  left_box_ = {b.x, top + cap + gap, wide, left_cap_};
  if (beside) switch_.make(room_, b.x + b.w - Switch::width(), b.y + (b.h - high) / 2);
  if (!foot) return;
  switch_.make(room_, b.x + b.w - Switch::width(), b.y + b.h - high);
  words_ = ui::label(room_, Font::BODY, theme::MUTED);
  words_box_ = {b.x, b.y + b.h - high, b.w - Switch::width() - ui::mm(1), high};
}

void Face::wheels(const Box &b, int cap) {
  wheels_ = true;
  const int between = std::max(ui::mm(2), cap * 36 / 100), wide = (b.w - between) / 2, dot = std::max(3, cap * 13 / 100);
  for (int i = 0; i < 2; ++i) wheel_[i].make(room_, {b.x + i * (wide + between), b.y, wide, b.h}, cap, full_);
  for (int i = 0; i < 2; ++i) {
    colon_[i] = lay(ui::block(room_, theme::INK), {b.x + wide + (between - dot) / 2, b.y + b.h / 2 + (i ? cap * 22 / 100 : -cap * 22 / 100) - dot / 2, dot, dot});
    lv_obj_set_style_radius(colon_[i], LV_RADIUS_CIRCLE, 0);
  }
  half_ = ui::label(wheel_[0].field, Font::BODY, theme::MUTED);
  ui::put(half_, ui::mm(1) + 1, ui::mm(1) + 1);
}

void Face::flat(const Box &all, bool with_days) {
  Box b = all;
  if (with_days) {
    const int row = ui::mm(7);
    b.h -= row + ui::px(6);
    days({b.x, b.y + b.h + ui::px(6), b.w, row}, row - 2);
  }
  const int side = std::max(ui::mm(20), Switch::width()), x = b.x + b.w - side, wide = b.w - side - ui::mm(3);
  wheels({b.x, b.y, wide, b.h}, std::min(b.h * 58 / 100, wide * 31 / 100));
  has_switch_ = true;
  switch_.make(room_, b.x + b.w - Switch::width(), b.y);
  left_ = ui::label(room_, Font::BODY, theme::INK);
  left_cap_ = ui::cap_height(Font::HEADLINE);
  const int small = with_days ? 0 : ui::cap_height(Font::BODY), foot = b.y + b.h - small;
  left_box_ = {x, foot - ui::mm(1) - (with_days ? 0 : ui::mm(1)) - left_cap_, side, left_cap_};
  if (with_days) return;
  words_ = ui::label(room_, Font::BODY, theme::MUTED);
  words_box_ = {x, foot, side, small};
}

void Face::tall(const Box &b) {
  const int small = ui::cap_height(Font::BODY_LARGE), high = Switch::height();
  // Room for seven days in a row is room for the switch beside the time too: else it stands at the foot, beside the days in words.
  const bool seven = b.w / 7 >= ui::mm(6), beside = seven;
  const int pitch = std::min(b.w / 7, ui::mm(12)), disc = std::min(pitch - ui::px(5), std::min(ui::mm(10), std::max(ui::mm(6), b.h * 17 / 100)));
  const int foot = seven ? disc : high;
  left_cap_ = std::clamp(b.h * 10 / 100, small, ui::mm(7));
  const bool line = b.h >= ui::mm(40), key = full_ && b.w >= ui::mm(50);
  const int said = std::max(left_cap_ + (line ? ui::mm(2) + small : 0), key ? ui::mm(9) : 0);

  // The wheels take what is left, and not more than looks well: what is over goes into the room between.
  int gap = std::max(ui::mm(2), b.h * 5 / 100);
  const int room = b.h - said - foot - 2 * gap, wide = b.w - (beside ? Switch::width() + ui::mm(4) : 0);
  const int cap = std::min(room * (full_ ? 46 : 58) / 100, wide * 31 / 100), tall = std::min(room, cap * (full_ ? 24 : 20) / 10);
  const int over = room - tall;
  gap += std::min(over / 3, ui::mm(4));
  int y = b.y + (b.h - said - foot - 2 * gap - tall) / 2;
  top_ = y, foot_ = y + tall + said + foot + 2 * gap;
  wheels({b.x, y, std::min(wide, cap * 44 / 10), tall}, cap);
  has_switch_ = true;
  if (beside) switch_.make(room_, b.x + b.w - Switch::width(), y + (tall - high) / 2);
  y += tall + gap;

  left_ = ui::label(room_, Font::BODY, theme::INK);
  if (key) {
    const int broad = std::min(b.w * 46 / 100, ui::mm(38));
    skip_.make(room_);
    skip_box_ = {b.x + b.w - broad, y + (said - ui::mm(9)) / 2, broad, ui::mm(9)};
    left_box_ = {b.x, y, b.w - broad - ui::mm(2), left_cap_};
  } else {
    left_box_ = {b.x, y, b.w, left_cap_};
  }
  if (line) {
    line_ = ui::label(room_, Font::BODY_LARGE, theme::MUTED);
    line_box_ = {b.x, y + left_cap_ + ui::mm(2), left_box_.w, small};
  } else {
    left_box_.y += (said - left_cap_) / 2;
  }
  y += said + gap;

  if (seven) {
    days({b.x, y, b.w, disc}, disc);
  } else {
    if (!beside) switch_.make(room_, b.x + b.w - Switch::width(), y);
    words_ = ui::label(room_, Font::BODY, theme::MUTED);
    words_box_ = {b.x, y, b.w - (beside ? 0 : Switch::width() + ui::mm(1)), foot};
  }
}

// From edge to edge where the room is as wide as they are, else in a row that starts where the time starts.
void Face::days(const Box &b, int disc) {
  const int step = std::min((b.w - disc) / 6, disc * 15 / 10);
  for (int d = 0; d < 7; ++d) {
    const int x = b.x + d * step, more = (step - disc) / 2, y = b.y + (b.h - disc) / 2;
    day_[d].make(room_, {x - more, b.y - ui::px(3), step, b.h + ui::px(6)}, {x, y, disc, disc});
  }
}

void Face::others(const Box &b) {
  const int high = b.h / MOST, in = ui::mm(3);
  for (int i = 0; i < MOST; ++i) {
    Row &r = row_[i];
    r.box = {b.x, b.y + i * high, b.w, high - ui::mm(1)};
    r.field = lay(ui::block(room_, theme::TRACK), r.box);
    lv_obj_set_style_radius(r.field, ui::mm(3), 0);
    ui::takes_taps(r.field);
    r.time = ui::label(room_, Font::HEADLINE, theme::INK);
    r.days = ui::label(room_, Font::BODY_LARGE, theme::MUTED);
    r.on.make(room_, b.x + b.w - in - Switch::width(), r.box.y + (r.box.h - Switch::height()) / 2);
  }
  add_.make(room_);
}

void Face::chips(const Box &b) {
  const int gap = ui::mm(2), wide = (b.w - (MOST - 1) * gap) / MOST;
  for (int i = 0; i < MOST; ++i) chip_[i].make(room_), chip_box_[i] = {b.x + i * (wide + gap), b.y, wide, b.h};
}

void Face::extras(const Box &b) {
  const int row = ui::mm(9), in = ui::mm(3), key = ui::mm(11);
  int y = b.y;
  snooze_name_ = ui::label(room_, Font::BODY_LARGE, theme::INK);
  ui::set_text(snooze_name_, plugin_->text("snooze"));
  ui::put(snooze_name_, b.x + in, y + (row - ui::cap_height(Font::BODY_LARGE)) / 2);
  const int right = b.x + b.w - in, value = ui::mm(17);
  less_.make(room_), more_.make(room_);
  less_box_ = {right - 2 * key - value, y, key, row}, more_box_ = {right - key, y, key, row};
  snooze_ = ui::label(room_, Font::BODY_LARGE, theme::INK);
  snooze_box_ = {right - key - value, y, value, row};
  y += row + ui::mm(3);
  sound_name_ = ui::label(room_, Font::BODY_LARGE, theme::INK);
  ui::set_text(sound_name_, plugin_->text(plugin_->can_sound() ? "sound" : "no_sound"));
  if (!plugin_->can_sound()) ui::set_color(sound_name_, theme::MUTED);
  ui::put(sound_name_, b.x + in, y + (row - ui::cap_height(Font::BODY_LARGE)) / 2);
  if (plugin_->can_sound()) hear_.make(room_), hear_box_ = {right - 2 * key - value, y, 2 * key + value, row};
  y += row + ui::mm(3);
  if (y + row <= b.y + b.h) remove_.make(room_), remove_box_ = {right - 2 * key - value, y, 2 * key + value, row};
}

// ---- What it says ----

// A tile shows the alarm that rings next. Whoever set or stopped another one here keeps seeing that for a while.
void Face::choose(const Alarms &a, uint32_t now) {
  if (held_ || (chosen_ && (full_ || millis() - touched_ < 20000))) return;
  chosen_ = full_;
  int which = a.bell.state != Bell::QUIET ? a.bell.which : now ? a.week.first(now) : NONE;
  for (int i = 0; which == NONE && i < MOST; ++i)
    if (a.week.alarm[i].there) which = i;
  which_ = std::max(which, 0);
}

void Face::show(const Alarms &a, uint32_t now) {
  choose(a, now);
  Week week = a.week;
  if (held_) {
    Alarm &mine = week.alarm[which_];
    if (steps_) mine.on = mine.there = true;
    mine.minute = stepped(start_, turning_, steps_);
  }
  say(week, a.bell, now);

  const Alarm &mine = week.alarm[which_];
  const bool rings = a.bell.state != Bell::QUIET && a.bell.which == which_, on = (mine.there && mine.on) || rings;
  turn(mine.minute, on);
  if (has_switch_) switch_.show(on);
  for (int d = 0; d < 7 && day_[0].made(); ++d) {
    const bool chosen = mine.days >> d & 1;
    day_[d].show(plugin_->text(LETTERS[d]), chosen ? on ? theme::ACCENT : theme::OFF : theme::TRACK, chosen);
  }
  if (words_) {
    ui::set_text(words_, plugin_->days(mine.days));
    ui::put(words_, words_box_.x, words_box_.y + (words_box_.h - ui::cap_height(Font::BODY)) / 2, words_box_.w);
  }

  const int cap = ui::cap_height(Font::HEADLINE);
  int free = NONE;
  for (int i = MOST - 1; i >= 0; --i)
    if (!week.alarm[i].there) free = i;
  if (row_[0].time) {
    for (int i = 0; i < MOST; ++i) {
      Row &r = row_[i];
      const Alarm &one = week.alarm[i];
      ui::show(r.field, one.there);
      ui::set_fill(r.field, tessera::Tone::NORMAL, i == which_ ? theme::TRACK : theme::CARD);
      r.on.show(one.on, one.there);
      ui::show(r.time, one.there), ui::show(r.days, one.there);
      if (!one.there) continue;
      const std::string time = plugin_->clock(one.minute);
      const int middle = r.box.y + r.box.h / 2, x = r.box.x + ui::mm(3);
      ui::set_text(r.time, time);
      ui::set_color(r.time, one.on ? theme::INK : theme::MUTED);
      ui::put(r.time, x, middle - cap / 2);
      const int from = x + ui::text_width(time.size() > 5 ? "00:00 AM" : "00:00", Font::HEADLINE) + ui::mm(3), room = r.box.x + r.box.w - Switch::width() - ui::mm(5) - from;
      std::string days = plugin_->days(one.days);
      if (ui::text_width(days, Font::BODY) > room) days = tessera::format(plugin_->text("n_days"), __builtin_popcount(one.days));
      const Font font = fitting(days, room, ui::cap_height(Font::BODY_LARGE));
      ui::set_font(r.days, font);
      ui::set_text(r.days, days);
      ui::put(r.days, from, middle + cap / 2 - ui::cap_height(font), room);
    }
  }
  if (chip_[0].made()) {
    Word words[MOST];
    int count = 0;
    for (int i = 0; i < MOST; ++i) {
      const Alarm &one = week.alarm[i];
      chip_[i].hide();
      at_[count] = i;
      if (one.there) words[count++] = {plugin_->clock(one.minute), "", 0, i == which_ ? theme::TRACK : theme::CARD};
    }
    if (free != NONE) at_[count] = free, words[count++] = {plugin_->text("add"), "", 0xF0415, theme::CARD};
    row(chip_, chip_box_, words, count);
    for (int i = count; i < MOST; ++i) at_[i] = NONE;
  }
  if (skip_.made()) {
    const bool skipped = week.skip.which == which_ && plugin_->skipped(which_);
    const uint32_t next = now ? week.next(which_, now) : 0;
    std::string word;
    if (skipped) word = plugin_->text("skipped");
    else if (next) {
      const auto t = tessera::local_time(next), today = tessera::local_time(now);
      const bool now_day = date_of(t) == date_of(today), tomorrow = date_of(t) == date_of(day(now, 1));
      word = tessera::fill(plugin_->text("skip"), "day", now_day ? plugin_->text("today") : tomorrow ? plugin_->text("tomorrow") : plugin_->day_name(weekday(t), true));
    }
    if (on && mine.days && !rings && !held_ && !word.empty()) skip_.show(skip_box_, word, skipped ? theme::ACCENT : theme::TRACK);
    else skip_.hide();
  }
  if (snooze_) {
    const std::string value = tessera::format(plugin_->text("n_min"), plugin_->snooze_minutes());
    middle(snooze_, value, Font::BODY_LARGE, snooze_box_.x + snooze_box_.w / 2, snooze_box_.y + snooze_box_.h / 2);
    less_.show(less_box_, "", theme::TRACK, 0xF0374), more_.show(more_box_, "", theme::TRACK, 0xF0415);
    if (hear_.made()) hear_.show(hear_box_, plugin_->text("hear"));
    if (remove_.made()) mine.there ? remove_.show(remove_box_, plugin_->text("remove")) : remove_.hide();
  }
  if (add_.made()) free != NONE ? add_.show(row_[free].box, plugin_->text("add_alarm"), theme::CARD, 0xF0415) : add_.hide();
}

// How long is left, or what is the matter instead.
void Face::say(const Week &week, const Bell &bell, uint32_t now) {
  const Alarm &mine = week.alarm[which_];
  std::string words, brief, line;
  bool quiet = false;
  if (!now) {
    words = brief = plugin_->text("no_clock"), quiet = true;
  } else if (bell.state != Bell::QUIET && bell.which == which_) {
    words = bell.state == Bell::RINGING ? std::string(plugin_->text("rings")) : tessera::fill(plugin_->text("again_at"), "time", plugin_->clock_at(bell.again()));
    brief = bell.state == Bell::RINGING ? words : plugin_->clock_at(bell.again());
  } else if (const uint32_t at = week.next(which_, now); at) {
    words = plugin_->left(now, at, false), brief = plugin_->left(now, at, true);
    // By day it is worth knowing when to go to bed; in bed what counts is how long is left.
    if (const uint32_t bed = at - 8 * 3600; at - now < 24 * 3600 && bed > now) line = tessera::fill(plugin_->text("bed_before"), "time", plugin_->clock_at(bed));
  } else {
    words = brief = plugin_->text(mine.there ? "off" : "no_alarm"), quiet = true;
  }
  if (!left_) return;
  const bool whole = ui::text_width(words, Font::BODY) <= left_box_.w;
  const std::string &said = whole ? words : brief;
  const Font font = fitting(said, left_box_.w, left_cap_);
  ui::set_font(left_, font);
  ui::set_text(left_, said);
  ui::set_color(left_, quiet ? theme::MUTED : theme::INK);
  ui::put(left_, left_box_.x, left_box_.y + left_box_.h - ui::cap_height(font), left_box_.w);
  if (!line_) return;
  // Where it is set, not on every tile.
  if (line.empty() && full_ && !snooze_ && !plugin_->can_sound() && !quiet) line = plugin_->text("no_sound");
  ui::set_font(line_, ui::text_width(line, Font::BODY_LARGE) <= line_box_.w ? Font::BODY_LARGE : Font::BODY);
  ui::set_text(line_, line);
  ui::put(line_, line_box_.x, line_box_.y, line_box_.w);
}

// The time as it is set, under a finger or at rest.
void Face::turn(int minute, bool on) {
  if (!wheels_) {
    const Clock c = parts(plugin_->clock(minute));
    time_.fit(c.hour + ":" + c.minute, time_box_.w * 96 / 100, time_box_.h * 12 / 10, time_box_.h);
    time_.put(time_box_.x, time_box_.y + time_box_.h - time_.cap());
    time_.ink(on ? theme::INK : theme::MUTED);
    return;
  }
  for (int i = 0; i < 2; ++i) {
    const auto word = [&](int by) { const Clock c = parts(plugin_->clock(stepped(minute, i, by))); return i ? c.minute : c.hour; };
    const bool mine = held_ && turning_ == i;
    wheel_[i].show(word(-1), word(0), word(1), on, mine, mine ? by_ : 0);
    ui::set_fill(colon_[i], tessera::Tone::NORMAL, on || held_ ? theme::INK : theme::SUBTLE);
  }
  ui::set_text(half_, parts(plugin_->clock(minute)).half);
}

// ---- What a finger does ----

void Face::change(const Alarm &alarm) {
  chosen_ = true, touched_ = millis();
  plugin_->set(which_, alarm);
}

void Face::drag(const tessera::Drag &drag) {
  using tessera::Drag;
  if (drag.phase == Drag::DOWN) {
    turning_ = drag.part == wheel_[1].field;
    start_ = plugin_->alarms.week.alarm[which_].minute;
    held_ = true, steps_ = by_ = 0;
    return;
  }
  if (!held_) return;
  if (drag.phase == Drag::LOST) { held_ = false; return; }
  const Wheel &wheel = wheel_[turning_];
  if (drag.phase == Drag::UP && !drag.moved) {
    // A tap takes the number that stands there.
    steps_ = drag.at.y < wheel.height() / 2 ? -1 : 1;
  } else {
    const int step = std::max(ui::mm(4), wheel.pitch()), dy = drag.at.y - drag.from.y;
    steps_ = -std::lround(float(dy) / step);
    by_ = (dy + steps_ * step) * wheel.pitch() / step;
  }
  if (drag.phase == Drag::MOVE) return ui::detent(drag, ((steps_ % 12) + 12) % 12, 0, 11);
  Alarm mine = plugin_->alarms.week.alarm[which_];
  mine.minute = stepped(start_, turning_, steps_);
  held_ = false;
  if (!steps_) return;
  mine.on = mine.there = true;  // who sets a time wants to be woken
  change(mine);
}

bool Face::tap(tessera::Point at) {
  Alarm mine = plugin_->alarms.week.alarm[which_];
  const Bell &bell = plugin_->alarms.bell;
  if (!has_switch_ || switch_.hit(at)) {
    if (bell.state != Bell::QUIET && bell.which == which_) return plugin_->up(), true;
    mine.on = !(mine.there && mine.on), mine.there = true;
    return change(mine), true;
  }
  for (int d = 0; d < 7; ++d)
    if (day_[d].hit(at)) {
      mine.days ^= 1 << d;
      mine.there = true;
      return change(mine), true;
    }
  if (skip_.hit(at)) return plugin_->skip(which_), true;
  for (int i = 0; i < MOST; ++i) {
    if (row_[i].on.hit(at)) {
      Alarm one = plugin_->alarms.week.alarm[i];
      one.on = !one.on;
      return plugin_->set(i, one), true;
    }
    const bool there = plugin_->alarms.week.alarm[i].there;
    if (there && row_[i].field && row_[i].box.has(at)) return which_ = i, chosen_ = true, touched_ = millis(), true;
    if (chip_[i].hit(at) && at_[i] != NONE) return which_ = plugin_->alarms.week.alarm[at_[i]].there ? at_[i] : plugin_->add(), chosen_ = true, touched_ = millis(), true;
  }
  if (add_.hit(at)) return which_ = plugin_->add(), chosen_ = true, true;
  if (less_.hit(at)) return plugin_->set_snooze_minutes(plugin_->snooze_minutes() - 1), true;
  if (more_.hit(at)) return plugin_->set_snooze_minutes(plugin_->snooze_minutes() + 1), true;
  if (hear_.hit(at)) return plugin_->hear(), true;
  if (remove_.hit(at)) {
    plugin_->set(which_, {});
    chosen_ = false;
    return true;
  }
  return false;
}

}  // namespace esphome::wake_up
