#pragma once
#include "esphome/core/component.h"
#include "esphome/components/number/number.h"
#include "esphome/components/smart_display/plugin_api.h"
#include "desk.h"

namespace esphome::desk_height {

class DeskHeight : public Component, public tessera::Plugin {
 public:
  void setup() override;
  void on_message(JsonObjectConst message) override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void set_sitting(number::Number *n) { sitting_ = n; }
  void set_standing(number::Number *n) { standing_ = n; }

  // The two heights, in centimetres, kept in the screen as entities of plugin.yaml.
  float sitting() const { return value(sitting_, 72); }
  float standing() const { return std::max(value(standing_, 112), sitting() + 10); }
  void keep(bool standing, float cm) const;

  // What is known of this desk; the same one for every tile and window of it.
  Desk &desk(const std::string &entity);
  bool upright(float cm) const { return cm * 2 >= sitting() + standing(); }
  // Asks how today went, from this sensor of the height; every ten minutes at most.
  void ask_today(Desk &desk, const std::string &sensor);

 private:
  static float value(const number::Number *n, float otherwise) { return n && std::isfinite(n->state) ? n->state : otherwise; }
  number::Number *sitting_{}, *standing_{};
  static constexpr int DESKS = 4;
  Desk desks_[DESKS];
};

std::string height_text(float cm, bool inches);  // "112", or "44" in inches

tessera::Tile *desk_tile(DeskHeight *plugin);
tessera::Card *heights_window(DeskHeight *plugin);  // window.cpp: where the two heights are set

}  // namespace esphome::desk_height
