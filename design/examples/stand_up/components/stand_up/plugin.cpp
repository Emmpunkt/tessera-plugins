// What goes on behind the tile: the clock that runs on every page, the day that outlives a restart, and the page of settings.
#include <cmath>
#include <memory>
#include "stand_up.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"

namespace esphome::stand_up {

namespace ui = tessera::ui;

void StandUp::setup() {
  add_tile("desk", [this]() { return make_tile(this); });
  kept_ = global_preferences->make_preference<Desk::Kept>(fnv1_hash("stand_up.day"), true);
}

// The day outlives a restart. It is written when somebody tapped or a stretch ended, some twenty times a day.
void StandUp::remember(uint32_t now) {
#ifndef USE_HOST  // the preview starts every picture with an empty desk
  const uint32_t epoch = tessera::epoch();
  if (!epoch || desk_.changes() == saved_) return;
  if (saved_ < 0) {
    std::unique_ptr<Desk::Kept> k(new Desk::Kept);
    if (kept_.load(k.get())) desk_.restore(*k, now, epoch);
    saved_ = 0;
    return;
  }
  saved_ = desk_.changes();
  const std::unique_ptr<Desk::Kept> k(new Desk::Kept(desk_.keep(now, epoch)));
  kept_.save(k.get());
#endif
}

void StandUp::on_interval(uint32_t now) {
  const auto time = [](const number::Number *n, float otherwise) {
    return uint32_t(std::isfinite(n->state) && n->state >= 1 ? n->state : otherwise) * Desk::MINUTE;
  };
  desk_.sit_ms = time(sit_, 45);
  desk_.stand_ms = time(stand_, 5);
  remember(now);
  const State before = desk_.state();
  if (!desk_.tick(now, tessera::epoch())) {
    // A tap on the tile answers the popup too.
    if (before != State::DUE && tessera::popup_shown(this) && !tried_) tessera::close_popup(this);
    return;
  }
  if (desk_.state() != State::DUE) return tessera::close_popup(this);
  // On a lit page with the tile on it the tile says it itself, on a card that turned orange.
  const bool tile = was_seen_ && now - seen_ < 1500 && !dark_;
  if (!tile && popup_->state) remind(false);
}

void StandUp::remind(bool tried) {
  tried_ = tried;
  tessera::show_popup(this, [this]() { return make_reminder(this); });
}

bool StandUp::settings(tessera::SettingsPage &page) {
  page.title = text("name");
  page.icon = ui::icon(0xF1239);
  const auto minutes = [&page, this](const char *label, int low, int high, int step, number::Number *n) {
    page.number(text(label), low, high, step, text("unit"), [n] { return int(n->state); }, [n](int v) {
      auto call = n->make_call();
      call.set_value(v);
      call.perform();
    });
  };
  minutes("set_sit", 15, 120, 5, sit_);
  minutes("set_stand", 1, 30, 1, stand_);
  page.toggle(text("set_popup"), [this] { return popup_->state; }, [this](bool on) { on ? popup_->turn_on() : popup_->turn_off(); });
  page.action(text("set_try"), ui::icon(0xF040A).c_str(), [this] { remind(true); });
  return true;
}

}  // namespace esphome::stand_up
