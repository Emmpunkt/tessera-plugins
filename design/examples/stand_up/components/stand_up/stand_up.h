#pragma once
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "esphome/components/number/number.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/smart_display/plugin_api.h"
#include "desk.h"

namespace esphome::stand_up {

// The plugin keeps the desk's time, on every page and while the screen sleeps. The tile (stand_up.cpp) and the popup (popup.cpp)
// only show it.
class StandUp : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_interval(uint32_t now) override;
  void on_standby(bool dark) override { dark_ = dark; }
  bool settings(tessera::SettingsPage &page) override;

  void set_sit(number::Number *n) { sit_ = n; }
  void set_stand(number::Number *n) { stand_ = n; }
  void set_popup(switch_::Switch *s) { popup_ = s; }

  Desk &desk() { return desk_; }
  void seen(uint32_t now) { seen_ = now, was_seen_ = true; }  // the tile is on the glass

 private:
  void remember(uint32_t now);
  void remind(bool tried);  // the popup; `tried` from the settings page
  Desk desk_;
  number::Number *sit_{}, *stand_{};
  switch_::Switch *popup_{};
  ESPPreferenceObject kept_;  // the day, for after a restart
  uint32_t seen_ = 0;
  int saved_ = -1;  // the desk's changes() when it was kept; -1 before the last day was read
  bool was_seen_ = false, dark_ = false, tried_ = false;
};

tessera::Tile *make_tile(StandUp *plugin);
tessera::Popup *make_reminder(StandUp *plugin);

}  // namespace esphome::stand_up
