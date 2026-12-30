#pragma once
#include "esphome/components/smart_display/plugin_api.h"
#include "esphome/components/smart_display/plugin_sound.h"
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "timers.h"

namespace esphome::kitchen_timer {

// Two timers for the whole screen: they run on whatever page is on the glass, and every tile and window shows the same two.
class KitchenTimer : public Component, public tessera::Plugin {
 public:
  void setup() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_interval(uint32_t now) override;
  void before_update() override { hush(); }
#ifdef USE_SPEAKER
  void set_speaker(speaker::Speaker *speaker) { sounds_.set_speaker(speaker), speaker_ = speaker; }
  void set_ding(tessera::Sound ding) { ding_ = ding; }
#endif

  Moment at(int i) const { return timers_[i].at(millis()); }
  int first() const;  // the one to look at: what is done, then what is done soonest
  int usual() const { return usual_; }

  void start(int i, int minutes);  // so long from now; 0 stops it
  void pause(int i);               // or goes on
  void stop(int i) { start(i, 0); }
  void more(int i);                // a minute, for what is not quite done
  void hush();                     // the bell, not the timer
  void take(int i, const Moment &example);

  std::string name(const Moment &m) const { return tessera::format(text("timer"), m.name); }  // "10 min timer"
  std::string since(const Moment &m) const;                                                   // "Since 07:49"

 private:
  void done(int i);
  void changed();
  void restore();

  Timer timers_[TIMERS];
  int usual_ = USUAL;
  // By the clock, so a restart spoils nothing. `left`: it stood still at so many seconds.
  struct Kept { struct One { uint32_t ends; int32_t left, total, name; } one[TIMERS]; int32_t usual; };
  ESPPreferenceObject kept_;
  bool restored_ = false, rings_ = false, holds_ = false;
  uint32_t rang_at_ = 0, ding_at_ = 0, lit_at_ = 0;
#ifdef USE_SPEAKER
  speaker::Speaker *speaker_{};
  tessera::SoundPlayer sounds_;
  tessera::Sound ding_;
#endif
};

}  // namespace esphome::kitchen_timer
