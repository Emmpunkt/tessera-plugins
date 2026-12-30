#pragma once
#include "esphome/components/smart_display/plugin_api.h"
#include "esphome/components/switch/switch.h"
#include "esphome/core/component.h"
#include "timer.h"

namespace esphome::pomodoro {

enum class Key : uint8_t;

// One timer for the screen: it runs on whatever page is on the glass, and every tile and window shows the same one.
class Pomodoro : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void set_popup(switch_::Switch *popup) { popup_ = popup; }

  void on_interval(uint32_t now) override;
  bool settings(tessera::SettingsPage &page) override;

  // What a key does; false when it was none.
  bool press(Key key);
  Timer timer;

 private:
  void over(Phase what);
  switch_::Switch *popup_ = nullptr;
};

}  // namespace esphome::pomodoro
