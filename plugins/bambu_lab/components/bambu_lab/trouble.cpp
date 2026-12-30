// What is wrong with the printer, whole: a short name for it, what Bambu Lab says about it and what helps, in the language of Home Assistant,
// and the code to look it up by. Under it what a person can do from here: look inside, or let it go on.
#include "bambu_lab.h"
#include "key.h"

namespace esphome::bambu_lab {

using tessera::Font;
namespace ui = tessera::ui;

namespace {

class TroublePopup : public tessera::Popup {
 public:
  TroublePopup(BambuLab *plugin, Printer *printer) : plugin_(plugin), printer_(printer) {}

  void open(const tessera::PopupContext &c) override {
    c_ = c;
    badge_ = ui::badge(c.parent, ICON_TROUBLE, Hue::ORANGE);
    lv_obj_set_size(badge_, c.key, c.key);
    title_ = ui::text(c.parent, Font::HEADLINE), words_ = ui::text(c.parent, Font::BODY_LARGE);
    code_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    for (Key *k : {&look_, &go_on_}) k->make(c.parent);
    paint();
  }
  void on_state(JsonObjectConst data) override {
    printer_->read(data);
    if (!printer_->fault && !printer_->notice) return tessera::close_popup(plugin_);  // it is over
    paint();
  }
  void on_theme() override { paint(); }
  void on_tap() override {
    const tessera::Point at = tessera::tap_point();
    if (at.y < keys_ || at.y >= keys_ + high_) return;
    const bool second = at.x >= split_;
    if (go_ && (second || !can_look_)) printer_->ask(Printer::RESUME);
    else if (can_look_) look_inside(*printer_);
    else return;
    tessera::close_popup(plugin_);
  }

 private:
  void paint() {
    const Printer &p = *printer_;
    const Trouble &trouble = p.fault ? p.fault : p.notice;
    ui::set_badge(badge_, ICON_TROUBLE, p.state() == Printer::FAILED ? Hue::RED : p.fault || p.pressing ? Hue::ORANGE : Hue::GREY);
    const std::string title = p.fault ? said(plugin_, p).hero : std::string(plugin_->text(p.pressing ? "look" : "notice")), words = roomy::plain(trouble.words);
    go_ = p.fault && p.main() == Printer::RESUME, can_look_ = p.can_look();
    high_ = go_ || can_look_ ? std::max(ui::mm(9), ui::line_height(Font::BODY_LARGE) + ui::mm(2)) : 0;
    const int gap = ui::mm(2), small = ui::cap_height(Font::BODY), code = *trouble.code ? small + ui::mm(2) : 0, foot = high_ ? high_ + ui::mm(4) : 0;
    ui::set_text(code_, trouble.code);
    ui::show(code_, *trouble.code);
    const int under = c_.key + ui::mm(3), named = std::min(wrapped_height(title, Font::BODY_LARGE, c_.width), 2 * ui::line_height(Font::BODY_LARGE)) + ui::mm(1);
    int y, air = ui::mm(4);
    if (under + named + wrapped_height(words, Font::BODY, c_.width) + code + foot <= c_.height) {
      y = under + place(title_, title, 0, under, c_.width, named + ui::mm(4), {Font::HEADLINE, Font::BODY_LARGE}) + ui::mm(1);
      y += place(words_, words, 0, y, c_.width, c_.height - y - code - foot, {Font::BODY_LARGE, Font::BODY});
      if (code) y = ui::put(code_, 0, y + ui::mm(2), c_.width);
    } else {
      // On a low glass the name and the code stand beside the sign, so that the words have the room.
      const int x = c_.key + gap, w = c_.width - x - c_.corner, line = ui::line_height(Font::BODY_LARGE), top = std::max(0, (c_.key - line - (code ? small + ui::mm(1) : 0)) / 2);
      place(title_, title, x, top, w, line, {Font::BODY_LARGE, Font::BODY});
      if (code) ui::put(code_, x, top + line + ui::mm(1), w);
      y = c_.key + ui::mm(1), air = gap;
      // The words are what it is for: when they need the keys' room too, those stay in the window behind it.
      if (high_ && wrapped_height(words, Font::BODY, c_.width) > c_.height - y - high_ - air) high_ = 0, go_ = can_look_ = false;
      y += place(words_, words, 0, y, c_.width, c_.height - y - (high_ ? high_ + air : 0), {Font::BODY_LARGE, Font::BODY});
    }
    y += high_ ? air : 0;
    keys_ = y, split_ = can_look_ && go_ ? (c_.width + gap) / 2 : 0;
    ui::show(look_.part(), can_look_);
    ui::show(go_on_.part(), go_);
    look_.fill(theme::TRACK), go_on_.fill(ui::pigment(Hue::ORANGE));
    if (can_look_) look_.place(0, y, go_ ? split_ - gap : c_.width, high_, plugin_->text("inside"), ICON_CAMERA);
    if (go_) go_on_.place(split_, y, c_.width - split_, high_, plugin_->text("go_on"));
  }
  // The larger font that leaves it whole, and else the smaller, cut at whole lines. Returns how high it is.
  int place(lv_obj_t *label, const std::string &says, int x, int y, int w, int room, std::initializer_list<Font> fonts) const {
    Font font = Font::BODY;
    int high = 0;
    for (const Font f : fonts) {
      font = f, high = wrapped_height(says, f, w);
      if (high <= room) break;
    }
    if (high > room) high = std::max(1, room / ui::line_height(font)) * ui::line_height(font);
    ui::set_font(label, font);
    ui::set_text(label, says);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_size(label, w, high);
    return high;
  }

  BambuLab *plugin_;
  Printer *printer_;
  tessera::PopupContext c_{};
  lv_obj_t *badge_{}, *title_{}, *words_{}, *code_{};
  Key look_, go_on_;
  bool go_ = false, can_look_ = false;
  int keys_ = 0, high_ = 0, split_ = 0;
};

}  // namespace

void show_trouble(BambuLab *plugin, Printer *printer) {
  tessera::show_popup(plugin, [=]() { return new TroublePopup(plugin, printer); });
}
void look_inside(const Printer &printer) { tessera::open_camera(roomy::plain(printer.camera), roomy::plain(printer.name)); }

}  // namespace esphome::bambu_lab
