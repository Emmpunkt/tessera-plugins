#pragma once
#include "esphome/components/datetime/time_entity.h"
#include "esphome/components/number/number.h"
#include "esphome/components/smart_display/plugin_api.h"
#include "esphome/components/smart_display/plugin_sound.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/text/text.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "alarms.h"

namespace esphome::wake_up {

// Everything there is to know at one moment. The plugin has the real one; an example (preview.yaml) has one of its own.
struct Alarms {
  Week week;
  Bell bell;
};

class WakeUp : public Component, public tessera::Plugin {
 public:
  void setup() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_interval(uint32_t now_ms) override;
  void before_update() override { hush(); }
  bool settings(tessera::SettingsPage &page) override;

  // An alarm is kept in three entities, so it outlives a restart and Home Assistant can set it.
  void set_alarm(int i, datetime::TimeEntity *time, text::Text *days, switch_::Switch *on) { kept_in_[i] = {time, days, on}; }
  void set_snooze(number::Number *snooze) { snooze_ = snooze; }
  void set_volume(number::Number *volume) { volume_ = volume; }
  void set_next(text_sensor::TextSensor *next) { next_ = next; }
#ifdef USE_SPEAKER
  void set_speaker(speaker::Speaker *speaker) { sounds_.set_speaker(speaker), speaker_ = speaker; }
  void set_sounds(tessera::Sound soft, tessera::Sound full) { soft_ = soft, full_ = full; }
#endif

  Alarms alarms;
  uint32_t now() const { return tessera::epoch() ? tessera::epoch() + shift_ : 0; }
  bool can_sound() const;
  int snooze_minutes() const;

  // What a hand does. Each of them is written down at once, so call them when the finger is off the glass.
  void set(int i, const Alarm &alarm);
  int add();                    // the alarm that is new
  void skip(int i);             // its next morning, or no longer
  bool skipped(int i) const;
  void set_snooze_minutes(int minutes);
  void hear();                  // the sound, once
  void snooze();
  void up();
  void take(const Alarms &example, uint32_t now);  // an example that is touched becomes the real thing

  // Its words.
  std::string clock(int minute) const;                     // "07:00", "7:00 AM"
  std::string clock_at(uint32_t at) const;
  std::string left(uint32_t now, uint32_t at, bool brief) const;  // "in 7 h 40 min", "Saturday, in 2 d"
  std::string days(uint8_t days) const;                    // "Weekdays"
  const char *day_name(int weekday, bool brief) const;

 private:
  struct Entities { datetime::TimeEntity *time; text::Text *days; switch_::Switch *on; };
  void read(Week &week) const;
  void begin(uint32_t now);
  void keep();
  void hushed();
  void ring();
  void hush();
  void sound(uint32_t now_ms);
  bool claim();
  void tell_next(uint32_t now);

  Entities kept_in_[MOST]{};
  number::Number *snooze_{}, *volume_{};
  text_sensor::TextSensor *next_{};
  struct Kept { Skip skip; uint32_t done; };
  ESPPreferenceObject kept_;
  bool begun_ = false, holds_ = false, hears_ = false;
  uint32_t shift_ = 0, looked_ = 0, told_ = 1, rang_at_ = 0, lit_at_ = 0, bell_at_ = 0;
#ifdef USE_SPEAKER
  speaker::Speaker *speaker_{};
  tessera::SoundPlayer sounds_;
  tessera::Sound soft_, full_;
#endif
};

}  // namespace esphome::wake_up
