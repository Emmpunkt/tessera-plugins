// What time do I get up, and how long do I have until then? The time is as large as the tile allows, "in 7 h 40 min" stands right under
// it, and the time itself is the control: the hours and the minutes are two wheels. A real switch, seven days, and nothing else.
//
//   alarms.h   the clock alone: when each alarm rings, the ring and the snooze; tested without a screen
//   parts.h    a wheel, a switch and a key
//   face       the layouts, from one cell to a page and the window, and what a finger does on them
//   ring.h     what is on the glass when it rings
//
// Here is what ties them together: the entities the alarms are kept in, the sound, and what survives a restart. Worth taking over: the
// wheel (Wheel, and Face::drag), and a ring that whatever a sleepy hand hits comes back.
#include "wake_up.h"
#include <ctime>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "face.h"
#include "ring.h"

namespace esphome::wake_up {
namespace {

const char *const TAG = "wake_up";

class AlarmTile : public tessera::Tile {
 public:
  explicit AlarmTile(WakeUp *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    tile_ = c.tile;
    face_.make(plugin_, c.parent, c.width, c.height, c.full ? Face::PAGE : Face::TILE, c.rows);
  }

  // The alarms are the screen's own; data comes only from an example (preview.yaml): a Thursday, at the hour it names.
  void on_state(JsonObjectConst data) override {
    const char *at = data["at"] | "";
    if (!*at) return;
    example_ = true;
    const uint32_t now = tessera::epoch();
    int days = 0;
    while (days < 6 && weekday(day(now, days)) != 3) ++days;
    at_ = moment(now, days, minute_of(at));
    own_ = {};
    int i = 0;
    for (JsonArrayConst one : data["alarms"].as<JsonArrayConst>()) {
      if (i == MOST) break;
      Alarm &a = own_.week.alarm[i++];
      a.there = true, a.minute = minute_of(one[0] | "7:00"), a.on = one[2] | true;
      const char *on = one[1] | "";
      for (int d = 0; d < 7 && on[d]; ++d) a.days |= (on[d] == '1') << d;
    }
    own_.bell.done = at_;
    if (data["rings"] | false) own_.bell.ring(at_, at_, 0);
  }

  void on_tick(uint32_t) override { face_.show(example_ ? own_ : plugin_->alarms, example_ ? at_ : plugin_->now()); }
  void on_theme() override { on_tick(0); }

  void on_tap() override {
    if (touched()) return;
    if (!face_.tap(tessera::tap_point())) {
      if (plugin_->alarms.bell.state == Bell::RINGING) plugin_->snooze();
      else tessera::open_card(plugin_->plugin_id(), "alarms", "", tile_);
    }
    on_tick(0);
  }
  void on_drag(const tessera::Drag &drag) override {
    if (touched()) return;
    face_.drag(drag);
    on_tick(0);
  }

 private:
  static int minute_of(const char *time) {
    int hour = 0, minute = 0;
    sscanf(time, "%d:%d", &hour, &minute);
    return hour * 60 + minute;
  }
  // The first touch on an example makes it real. True when that made it ring: the popup is the answer to that touch.
  bool touched() {
    if (!example_) return false;
    example_ = false;
    plugin_->take(own_, at_);
    on_tick(0);
    return own_.bell.state == Bell::RINGING;
  }

  WakeUp *plugin_;
  Face face_;
  Alarms own_;
  uint32_t at_ = 0;
  int tile_ = -1;
  bool example_ = false;
};

class AlarmWindow : public tessera::Card {
 public:
  explicit AlarmWindow(WakeUp *plugin) : plugin_(plugin) {}
  void open(const tessera::CardContext &c) override {
    const int in = ui::large() ? ui::mm(3) : ui::px(8);
    auto *card = lay(ui::block(c.parent, theme::CARD), {0, 0, c.width, c.height});
    lv_obj_set_style_radius(card, ui::mm(3), 0);
    auto *room = lay(ui::block(card, theme::CARD), {in, in, c.width - 2 * in, c.height - 2 * in});
    lv_obj_set_style_radius(room, 0, 0);
    in_ = in;
    face_.make(plugin_, room, c.width - 2 * in, c.height - 2 * in, Face::WINDOW);
    on_tick(0);
  }
  void on_tick(uint32_t) override { face_.show(plugin_->alarms, plugin_->now()); }
  void on_theme() override { on_tick(0); }
  void on_tap() override {
    const tessera::Point at = tessera::tap_point();
    face_.tap({at.x - in_, at.y - in_});
    on_tick(0);
  }
  void on_drag(const tessera::Drag &drag) override {
    face_.drag(drag);
    on_tick(0);
  }

 private:
  WakeUp *plugin_;
  Face face_;
  int in_ = 0;
};

}  // namespace

void WakeUp::setup() {
  add_tile("alarm", [this]() { return new AlarmTile(this); });
  add_card("alarms", [this]() { return new AlarmWindow(this); }, true);
  add_bar_item("next", [this]() {
    tessera::BarItem item;
    const uint32_t at = now();
    if (!at) return item;
    const int which = alarms.week.first(at);
    const uint32_t rings = which == NONE ? 0 : alarms.week.next(which, at);
    item.icon = 0xF0020;
    item.shown = alarms.bell.state != Bell::QUIET || (rings && rings - at < 24 * 3600);
    if (alarms.bell.state != Bell::QUIET) item.tone = tessera::Tone::ACCENT;
    item.text = clock_at(alarms.bell.state == Bell::SNOOZING ? alarms.bell.again() : alarms.bell.state == Bell::RINGING ? alarms.bell.first : rings);
    return item;
  });
}

// ---- What is kept ----

// An alarm in its three entities: the days are seven signs, Monday first ("1111100"), or "-" where there is no alarm.
void WakeUp::read(Week &week) const {
  for (int i = 0; i < MOST; ++i) {
    const Entities &e = kept_in_[i];
    Alarm &a = week.alarm[i];
    a.there = e.days->state.size() == 7;
    a.on = a.there && e.on->state;
    a.minute = e.time->hour * 60 + e.time->minute;
    a.days = 0;
    for (int d = 0; a.there && d < 7; ++d) a.days |= (e.days->state[d] == '1') << d;
  }
}

void WakeUp::begin(uint32_t now) {
  begun_ = true;
  read(alarms.week);
  kept_ = global_preferences->make_preference<Kept>(fnv1_hash("wake_up_kept_2"));
  Kept kept;
  if (kept_.load(&kept)) {
    alarms.week.skip = kept.skip, alarms.bell.done = kept.done;
  } else {
    alarms.bell.done = now;  // the first time: an alarm of an hour ago is none
    keep();
  }
}

// Only when a hand let go or somebody got up, a few times a day at the most: flash wears out.
void WakeUp::keep() {
  Kept kept{alarms.week.skip, alarms.bell.done};
  kept_.save(&kept);
}

bool WakeUp::can_sound() const {
#ifdef USE_SPEAKER
  return speaker_ != nullptr;
#else
  return false;
#endif
}

int WakeUp::snooze_minutes() const { return snooze_ && !std::isnan(snooze_->state) ? int(snooze_->state) : 9; }

// ---- What a hand does ----

void WakeUp::set(int i, const Alarm &alarm) {
  const Entities &e = kept_in_[i];
  const Alarm was = alarms.week.alarm[i];
  alarms.week.alarm[i] = alarm;
  std::string days = alarm.there ? "" : "-";
  for (int d = 0; alarm.there && d < 7; ++d) days += alarm.days >> d & 1 ? '1' : '0';
  if (days != e.days->state) e.days->make_call().set_value(days).perform();
  if (was.minute != alarm.minute) e.time->make_call().set_time(alarm.minute / 60, alarm.minute % 60, 0).perform();
  if (e.on->state != alarm.on) alarm.on ? e.on->turn_on() : e.on->turn_off();
  // A time that has just gone is one for tomorrow, not one that was missed.
  alarms.bell.done = std::max(alarms.bell.done, now());
  tessera::refresh();
}

int WakeUp::add() {
  for (int i = 0; i < MOST; ++i)
    if (!alarms.week.alarm[i].there) {
      Alarm one;
      one.there = one.on = true;
      set(i, one);
      return i;
    }
  return 0;
}

bool WakeUp::skipped(int i) const { return alarms.week.skip.which == i && alarms.week.skip.date >= date_of(tessera::local_time(now())); }

void WakeUp::skip(int i) {
  if (skipped(i)) {
    alarms.week.skip = {};
  } else if (const uint32_t next = alarms.week.next(i, now())) {
    alarms.week.skip = {date_of(tessera::local_time(next)), i};
  }
  keep();
  tessera::refresh();
}

void WakeUp::set_snooze_minutes(int minutes) {
  if (snooze_) snooze_->make_call().set_value(std::clamp(minutes, 1, 30)).perform();
}

void WakeUp::snooze() {
  if (alarms.bell.state != Bell::RINGING) return;
  alarms.bell.still = snooze_minutes() * 60;
  alarms.bell.snooze(now());
  hush();
  tessera::close_popup(this);
  tessera::refresh();
}

void WakeUp::up() {
  if (alarms.bell.state == Bell::QUIET) return;
  alarms.bell.up(now());
  hushed();
  tessera::close_popup(this);
  tessera::emit(this, "stopped");
  tessera::refresh();
}

// It is over, for this morning. One without days was for once.
void WakeUp::hushed() {
  hush();
  Alarm one = alarms.week.alarm[alarms.bell.which];
  if (!one.days && one.on) one.on = false, set(alarms.bell.which, one);
  keep();
}

void WakeUp::take(const Alarms &example, uint32_t now) {
  shift_ = now - tessera::epoch();
  alarms = example;
  if (alarms.bell.state == Bell::RINGING) ring();
}

// ---- The ring ----

void WakeUp::on_interval(uint32_t now_ms) {
  const uint32_t at = now();
  if (!at) return;
  if (!begun_) begin(at);
  if (alarms.bell.state == Bell::RINGING) sound(now_ms);
  if (at == looked_) return;  // the rest once a second
  looked_ = at;
  // Somebody may have set one in Home Assistant.
  if (!shift_) {
    Week week = alarms.week;
    read(week);
    if (!std::equal(week.alarm, week.alarm + MOST, alarms.week.alarm)) {
      alarms.week = week;
      alarms.bell.done = std::max(alarms.bell.done, at);
      tessera::refresh();
    }
  }
  const Bell::State was = alarms.bell.state;
  alarms.bell.still = snooze_minutes() * 60;
  if (alarms.bell.move(at, alarms.week)) {
    const Bell::State is = alarms.bell.state;
    ESP_LOGI(TAG, "The alarm of %s: %s", clock_at(alarms.bell.first).c_str(), is == Bell::RINGING ? "it rings" : is == Bell::SNOOZING ? "nobody there, again after a snooze" : "nobody got up, it gives up");
    if (is == Bell::RINGING) {
      ring();
      if (was == Bell::QUIET) tessera::emit(this, "rings");
    } else {
      is == Bell::QUIET ? hushed() : hush();
      tessera::close_popup(this);
    }
    tessera::refresh();
  }
  tell_next(at);
}

void WakeUp::ring() {
  rang_at_ = lit_at_ = millis();
  bell_at_ = 0;
  tessera::show_popup(this, [this]() { return new Ringing(this); }, tessera::PopupWidth::PAGE);
}

bool WakeUp::claim() {
#ifdef USE_SPEAKER
  if (speaker_ == nullptr) return false;
  if (!holds_)
    holds_ = tessera::audio::claim(tessera::audio::Side::OUT, tessera::audio::Role::VOICE, 1, [this]() {  // the doorbell goes first
      holds_ = hears_ = false;
      sounds_.stop();
      tessera::audio::restore_volume(this);
    });
#endif
  return holds_;
}

void WakeUp::sound(uint32_t now_ms) {
  // The glass stays lit: on a screen without a speaker it is all there is.
  if (now_ms - lit_at_ >= 10000) lit_at_ = now_ms, tessera::wake(this);
#ifdef USE_SPEAKER
  if (!claim() || sounds_.playing() || (bell_at_ && now_ms - bell_at_ < 2600)) return;
  // The first half minute it is a few soft notes at the screen's own volume. Then the whole tune, louder every time until it is as
  // loud as was asked for, a minute later.
  const float passed = (now_ms - rang_at_) / 1000.0f, full = volume_ && !std::isnan(volume_->state) ? volume_->state / 100 : 0.7f;
  if (passed > 30) tessera::audio::raise_volume(this, full * std::clamp(0.3f + (passed - 30) / 60 * 0.7f, 0.3f, 1.0f));
  sounds_.play(passed > 30 ? full_ : soft_);
  bell_at_ = now_ms;
#endif
}

void WakeUp::hear() {
#ifdef USE_SPEAKER
  if (alarms.bell.state != Bell::QUIET || !claim()) return;
  hears_ = true;
  sounds_.play(full_);
#endif
}

void WakeUp::hush() {
#ifdef USE_SPEAKER
  sounds_.stop();
  hears_ = false;
  if (!holds_) return;
  holds_ = false;
  tessera::audio::restore_volume(this);
  tessera::audio::release(tessera::audio::Side::OUT, tessera::audio::Role::VOICE, 1);
#endif
}

void WakeUp::loop() {
#ifdef USE_SPEAKER
  sounds_.loop();
  if (hears_ && !sounds_.playing()) hush();
#endif
}

// The next alarm as a moment, for Home Assistant: an automation can wait for it, or for half an hour before.
void WakeUp::tell_next(uint32_t now) {
  if (next_ == nullptr) return;
  const int which = alarms.week.first(now);
  const uint32_t at = which == NONE ? 0 : alarms.week.next(which, now);
  if (at == told_) return;
  told_ = at;
  char text[32] = "";
  if (at) {
    const time_t t = at;
    tm utc;
    gmtime_r(&t, &utc);
    strftime(text, sizeof text, "%Y-%m-%dT%H:%M:%S+00:00", &utc);
  }
  next_->publish_state(text);
}

// ---- Its words ----

std::string WakeUp::clock_at(uint32_t at) const { return tessera::clock_text(at); }

std::string WakeUp::clock(int minute) const {
  if (const uint32_t at = now()) return clock_at(moment(at, 1, minute));
  char text[8];
  snprintf(text, sizeof text, "%d:%02d", minute / 60, minute % 60);
  return text;
}

const char *WakeUp::day_name(int weekday, bool brief) const {
  static constexpr const char *NAMES[] = {"monday", "tuesday", "wednesday", "thursday", "friday", "saturday", "sunday"};
  static constexpr const char *BRIEF[] = {"mon", "tue", "wed", "thu", "fri", "sat", "sun"};
  return text(brief ? BRIEF[weekday] : NAMES[weekday]);
}

std::string WakeUp::left(uint32_t now, uint32_t at, bool brief) const {
  const int all = (at - now + 59) / 60, hours = all / 60, minutes = all % 60;
  char h[8], m[8];
  snprintf(h, sizeof h, "%d", hours);
  snprintf(m, sizeof m, brief ? "%02d" : "%d", minutes);
  if (!hours) return tessera::format(text("in_min"), minutes);
  if (all < DAY) return tessera::fill(tessera::fill(text(minutes ? brief ? "in_h_m_brief" : "in_h_m" : "in_h"), "h", h).c_str(), "m", m);
  // Further away the day says it best.
  const int day = weekday(tessera::local_time(at));
  if (brief) return day_name(day, true);
  return tessera::format(tessera::fill(text("in_days"), "day", day_name(day, true)).c_str(), (all + DAY / 2) / DAY);
}

std::string WakeUp::days(uint8_t days) const {
  if (!days) return text("once");
  if (days == 0x7F) return text("every_day");
  if (days == 0x1F) return text("weekdays");
  if (days == 0x60) return text("weekend");
  // Three or more in a row are said as "Mon-Thu".
  int first = 0, count = __builtin_popcount(days);
  while (!(days >> first & 1)) ++first;
  if (count > 2 && days == ((1 << count) - 1) << first) return std::string(day_name(first, true)) + "-" + day_name(first + count - 1, true);
  std::string all;
  for (int d = 0; d < 7; ++d)
    if (days >> d & 1) all += (all.empty() ? "" : ", ") + std::string(day_name(d, true));
  return all;
}

bool WakeUp::settings(tessera::SettingsPage &page) {
  page.icon = "\U000F0020";
  page.card(text("alarms"), "\U000F0020", "alarms");
  page.toggle(text("skip_next"), [this] { const int i = alarms.week.skip.which; return i != NONE && skipped(i); }, [this](bool on) {
    const int i = on ? alarms.week.first(now()) : alarms.week.skip.which;
    if (i != NONE && skipped(i) != on) skip(i);
  });
  page.number(text("snooze"), 1, 30, 1, " min", [this] { return snooze_minutes(); }, [this](int minutes) { set_snooze_minutes(minutes); });
  if (can_sound()) {
    page.number(text("volume"), 20, 100, 10, "%", [this] { return int(volume_->state); }, [this](int v) { volume_->make_call().set_value(v).perform(); });
    page.action(text("hear"), "\U000F009E", [this] { hear(); });
  } else {
    page.info(text("sound"), [this] { return std::string(text("no_sound")); });
  }
  return true;
}

}  // namespace esphome::wake_up
