#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"
#include "pen.h"
#include "printer.h"

namespace esphome::bambu_lab {

// The plugin: an ESPHome component and a tessera::Plugin. It registers its tile and its card, and keeps the printers: a board
// without PSRAM makes a tile anew when its page comes back, and a pause may be on its way then.
class BambuLab : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  Printer *printer(int tile);
  // The course of both temperatures, asked again every five minutes for as long as somebody looks at it.
  void ask_course(Printer *printer);
  void on_message(JsonObjectConst message) override;

 private:
  struct Kept { int tile; Printer *printer; };
  tessera::List<Kept> printers_;
};

// What a printer has to say: a share or a few words as the answer, when it is done or what to do under that, and how long still.
struct Said {
  std::string name, hero, unit, when, left;
  std::string brief;  // how long still, for a line that is too short for `left`
};
Said said(const BambuLab *plugin, const Printer &p);
// One hue for "at work"; orange when it waits for somebody, red when it went wrong, grey when it rests.
Hue hue_of(const Printer &p);

}  // namespace esphome::bambu_lab
