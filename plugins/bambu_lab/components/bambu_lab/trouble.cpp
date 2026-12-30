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
    const int gap = ui::mm(2), below = ui::cap_height(Font::BODY) + ui::mm(3) + (high_ ? high_ + ui::mm(4) : 0);
    int y = c_.key + ui::mm(3);
    y += place(title_, title, c_.height - y, y, {Font::HEADLINE, Font::BODY_LARGE}) + ui::mm(1);
    y += place(words_, words, c_.height - y - below, y, {Font::BODY_LARGE, Font::BODY}) + ui::mm(2);
    ui::set_text(code_, trouble.code);
    ui::show(code_, *trouble.code);
    if (*trouble.code) y = ui::put(code_, 0, y, c_.width) + ui::mm(4);
    keys_ = y, split_ = can_look_ && go_ ? (c_.width + gap) / 2 : 0;
    ui::show(look_.part(), can_look_);
    ui::show(go_on_.part(), go_);
    look_.fill(theme::TRACK), go_on_.fill(theme::ACCENT);
    if (can_look_) look_.place(0, y, go_ ? split_ - gap : c_.width, high_, plugin_->text("inside"), ICON_CAMERA);
    if (go_) go_on_.place(split_, y, c_.width - split_, high_, plugin_->text("go_on"));
  }
  // The larger font that leaves it whole, and else the smaller, cut at whole lines. Returns how high it is.
  int place(lv_obj_t *label, const std::string &says, int room, int y, std::initializer_list<Font> fonts) const {
    Font font = Font::BODY;
    int high = 0;
    for (const Font f : fonts) {
      font = f, high = wrapped_height(says, f, c_.width);
      if (high <= room) break;
    }
    if (high > room) high = std::max(1, room / ui::line_height(font)) * ui::line_height(font);
    ui::set_font(label, font);
    ui::set_text(label, says);
    lv_obj_set_pos(label, 0, y);
    lv_obj_set_size(label, c_.width, high);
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
