// How long until it is ready? The time left is as large as the tile allows, "Ready at 18:42" stands right under it, and one line or ring
// empties with it. That line is also how you set it: a finger takes it along. A key starts 1, 5 or 10 minutes, and then the same keys
// are Pause and Stop. A second timer stands beside it, small, until it is the first that is done.
//
//   timers.h   the two timers and the scale a finger goes along; no glass, no words
//   parts.h    the running digits and a key
//   face       the layout for each shape and what a finger does there. The window is the same face
//
// Here is what ties them together: the tile, the window, the popup when it is done, the bell, and what survives a restart. Worth taking
// over: digits of which only the ones that change are drawn, a scale that is fine at first and coarse later, and a timer that goes on
// counting after its end, so it can say since when it is ready.
#include "kitchen_timer.h"
#include "esphome/core/hal.h"
#include "face.h"

namespace esphome::kitchen_timer {
namespace {

class TimerTile : public tessera::Tile {
 public:
  explicit TimerTile(KitchenTimer *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    tile_ = c.tile, page_ = c.full;
    face_.make(plugin_, c.parent, c.width, c.height, c.full ? 0 : c.rows, c.full);
  }

  // The timers are the screen's own; data comes only from an example (preview.yaml), which shows them at one moment.
  void on_state(JsonObjectConst data) override {
    int i = 0;
    for (JsonObjectConst one : data["timers"].as<JsonArrayConst>()) {
      if (i == TIMERS) break;
      Moment &m = own_[i++];
      m.name = one["set"] | 10, m.total = m.name * 60, m.left = one["left"] | m.total;
      m.state = (one["paused"] | false) ? State::PAUSED : m.left > 0 ? State::RUNS : State::DONE;
      example_ = true;
    }
  }

  void on_tick(uint32_t) override { example_ ? face_.show(own_) : face_.show(); }
  void on_theme() override { on_tick(0); }

  // A tap on the time opens the window of a timer that runs, so a hand that brushes past never stops it.
  void on_tap() override {
    if (!touched() && !face_.tap(tessera::tap_point())) open();
    on_tick(0);
  }
  void on_drag(const tessera::Drag &drag) override {
    if (!touched() && !face_.drag(drag)) open();
    on_tick(0);
  }

 private:
  void open() { if (!page_) tessera::open_card(plugin_->plugin_id(), "timers", "", tile_); }
  // The first touch on an example makes it real. True when that made one ring: the popup is the answer to that touch.
  bool touched() {
    if (!example_) return false;
    example_ = false;
    bool rings = false;
    for (int i = 0; i < TIMERS; ++i) plugin_->take(i, own_[i]), rings |= own_[i].state == State::DONE;
    on_tick(0);
    return rings;
  }
  KitchenTimer *plugin_;
  Face face_;
  Moment own_[TIMERS];
  int tile_ = -1;
  bool page_ = false, example_ = false;
};

class TimerWindow : public tessera::Card {
 public:
  explicit TimerWindow(KitchenTimer *plugin) : plugin_(plugin) {}
  void open(const tessera::CardContext &c) override {
    in_ = ui::large() ? ui::mm(3) : ui::px(8);
    auto *card = lay(ui::block(c.parent, theme::CARD), {0, 0, c.width, c.height});
    lv_obj_set_style_radius(card, ui::mm(3), 0);
    auto *room = lay(ui::block(card, theme::CARD), {in_, in_, c.width - 2 * in_, c.height - 2 * in_});
    lv_obj_set_style_radius(room, 0, 0);
    face_.make(plugin_, room, c.width - 2 * in_, c.height - 2 * in_, 0, true);
    face_.show();
  }
  void on_tick(uint32_t) override { face_.show(); }
  void on_theme() override { face_.show(); }
  void on_tap() override {
    const tessera::Point at = tessera::tap_point();
    face_.tap({at.x - in_, at.y - in_});
    face_.show();
  }
  void on_drag(const tessera::Drag &drag) override {
    face_.drag(drag);
    face_.show();
  }

 private:
  KitchenTimer *plugin_;
  Face face_;
  int in_ = 0;
};

// It is ready. Two keys: a minute more, or stop. The close key silences the bell, and the tile goes on saying since when.
class Ready : public tessera::Popup {
 public:
  Ready(KitchenTimer *plugin, int which) : plugin_(plugin), which_(which) {}

  void open(const tessera::PopupContext &c) override {
    const int high = ui::mm(ui::large() ? 12 : 9), gap = ui::mm(2), cap = ui::pictures() ? ui::mm(9) : ui::cap_height(Font::VALUE);
    word_.make(c.parent, theme::INK);
    word_.fit(plugin_->text("ready"), c.width - c.corner - ui::mm(2), cap * 2, cap);
    word_.put(0, word_.cap() - word_.rise());
    const Moment m = plugin_->at(which_);
    const std::string line = plugin_->name(m) + ", " + plugin_->since(m);
    const Font font = fitting(line, c.width, ui::cap_height(Font::BODY_LARGE));
    auto *label = ui::label(c.parent, font, theme::MUTED);
    ui::set_text(label, line);
    int y = word_.cap() + ui::mm(3);
    ui::put(label, 0, y, c.width);
    y += ui::cap_height(font) + ui::mm(4);
    const int half = (c.width - gap) / 2;
    for (auto &k : key_) k.make(c.parent);
    const Box boxes[] = {{0, y, half, high}, {c.width - half, y, half, high}};
    const Word words[] = {{plugin_->text("more"), plugin_->text("more_brief")}, {plugin_->text("stop"), plugin_->text("stop"), 0, theme::ACCENT}};
    row(key_, boxes, words, 2);
  }
  void on_tap() override {
    const tessera::Point at = tessera::tap_point();
    if (key_[0].hit(at)) plugin_->more(which_);
    else if (key_[1].hit(at)) plugin_->stop(which_);
    else return;
    tessera::close_popup(plugin_);
  }
  void on_dismiss() override { plugin_->hush(); }

 private:
  KitchenTimer *plugin_;
  int which_;
  BigWord word_;
  Button key_[2];
};

}  // namespace

void KitchenTimer::setup() {
  kept_ = global_preferences->make_preference<Kept>(fnv1_hash("kitchen_timer_kept"));
  add_tile("timer", [this]() { return new TimerTile(this); });
  add_card("timers", [this]() { return new TimerWindow(this); }, true);
  add_bar_item("left", [this]() {
    tessera::BarItem item;
    const Moment m = at(first());
    item.shown = m.state != State::REST;
    item.icon = 0xF051B;
    item.text = m.state == State::DONE ? std::string(text("ready")) : m.left <= 60 ? tessera::format(text("n_sec"), m.left) : tessera::format(text("n_min"), (m.left + 59) / 60);
    if (m.state == State::DONE) item.tone = tessera::Tone::ACCENT;
    return item;
  });
}

int KitchenTimer::first() const { return sooner(at(1), at(0)); }

// ---- What a hand does ----

void KitchenTimer::changed() {
  Kept kept{};
  const uint32_t clock = tessera::epoch();
  for (int i = 0; i < TIMERS; ++i) {
    const Moment m = at(i);
    if (m.state == State::PAUSED) kept.one[i] = {0, m.left, m.total, m.name};
    else if (clock && m.state == State::RUNS) kept.one[i] = {clock + m.left, 0, m.total, m.name};
  }
  kept.usual = usual_;
  kept_.save(&kept);  // only when a hand let go, never while it turns: flash wears out
  tessera::refresh();
}

void KitchenTimer::start(int i, int minutes) {
  hush();
  if (minutes) usual_ = minutes, timers_[i].start(millis(), minutes * 60, minutes * 60, minutes);
  else timers_[i].stop();
  changed();
}

void KitchenTimer::more(int i) {
  hush();
  timers_[i].start(millis(), 60, 60, at(i).name);
  changed();
}

void KitchenTimer::pause(int i) {
  at(i).state == State::PAUSED ? timers_[i].resume(millis()) : timers_[i].pause(millis());
  changed();
}

void KitchenTimer::take(int i, const Moment &example) {
  const uint32_t now = millis();
  if (example.state == State::REST) return timers_[i].stop();
  timers_[i].start(now, example.left, example.total, example.name);
  if (example.state == State::PAUSED) timers_[i].pause(now);
  if (timers_[i].move(now)) done(i);
}

// ---- The clock ----

void KitchenTimer::on_interval(uint32_t now) {
  if (!restored_) restore();
  for (int i = 0; i < TIMERS; ++i)
    if (timers_[i].move(now)) done(i);
  if (!rings_) return;
  // Three minutes, for who is in the garden; the tile goes on saying since when it is ready.
  if (now - rang_at_ > 180000) return hush();
  if (now - lit_at_ > 10000) lit_at_ = now, tessera::wake(this);
#ifdef USE_SPEAKER
  if (speaker_ == nullptr) return;
  if (!holds_)
    holds_ = tessera::audio::claim(tessera::audio::Side::OUT, tessera::audio::Role::VOICE, 2, [this]() {
      holds_ = false;
      sounds_.stop();
      tessera::audio::restore_volume(this);
    });
  if (!holds_ || sounds_.playing() || (ding_at_ && now - ding_at_ < 2500)) return;
  tessera::audio::raise_volume(this, 0.6f);  // over a cooker hood
  sounds_.play(ding_);
  ding_at_ = now;
#endif
}

void KitchenTimer::done(int i) {
  rings_ = true;
  rang_at_ = lit_at_ = millis();
  ding_at_ = 0;
  tessera::refresh();
  JsonDocument fields;
  fields["minutes"] = at(i).name;
  tessera::emit(this, "ready", fields.as<JsonObjectConst>());
  tessera::show_popup(this, [this, i]() { return new Ready(this, i); });
}

void KitchenTimer::hush() {
  rings_ = false;
#ifdef USE_SPEAKER
  sounds_.stop();
  if (!holds_) return;
  holds_ = false;
  tessera::audio::restore_volume(this);
  tessera::audio::release(tessera::audio::Side::OUT, tessera::audio::Role::VOICE, 2);
#endif
}

void KitchenTimer::loop() {
#ifdef USE_SPEAKER
  sounds_.loop();
#endif
}

void KitchenTimer::restore() {
  const uint32_t clock = tessera::epoch();
  if (!clock) return;
  restored_ = true;
  Kept kept;
  if (!kept_.load(&kept)) return;
  if (kept.usual > 0) usual_ = kept.usual;
  for (int i = 0; i < TIMERS; ++i) {
    const auto &one = kept.one[i];
    if (!one.total || at(i).state != State::REST) continue;
    // One that ended while the screen was off still rings, for ten minutes.
    if (!one.left && clock > one.ends + 600) continue;
    timers_[i].start(millis(), one.left ? one.left : int32_t(one.ends - clock), one.total, one.name);
    if (one.left) timers_[i].pause(millis());
  }
}

std::string KitchenTimer::since(const Moment &m) const {
  const uint32_t clock = tessera::epoch();
  if (clock) return tessera::fill(text("since"), "time", tessera::clock_text(clock + m.left));
  return tessera::format(text("ago"), -m.left / 60);
}

}  // namespace esphome::kitchen_timer
