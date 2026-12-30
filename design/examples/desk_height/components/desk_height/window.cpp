// The window: the two heights somebody works at, each with its own bar, and a key that takes the height the desk has now. The desk
// itself does not move from here.
#include "desk_height.h"
#include "height_bar.h"
#include "key.h"

namespace esphome::desk_height {
namespace {

class Heights : public tessera::Card {
 public:
  explicit Heights(DeskHeight *plugin) : plugin_(plugin) {}

  void open(const tessera::CardContext &c) override {
    w_ = c.width, h_ = c.height;
    desk_ = &plugin_->desk(c.entity);
    key_h_ = ui::mm(10);
    const int gap = ui::mm(w_ > ui::mm(100) ? 16 : 6), head = ui::cap_height(Font::TITLE) + ui::mm(3);
    side_w_ = (w_ - gap) / 2;
    for (int i = 0; i < 2; ++i) {
      Side &s = side_[i];
      const int x = s.x = i * (side_w_ + gap), bar = x + side_w_ - HeightBar::wide();
      s.name = ui::label(c.parent, Font::TITLE);
      ui::set_text(s.name, plugin_->text(i ? "standing" : "sitting"));
      ui::put(s.name, x, 0, side_w_);
      s.number = ui::value(c.parent, Font::VALUE);
      ui::set_value_font(s.number, ui::fit("128", key_w_ = bar - ui::mm(3) - x, std::min(h_ - head - key_h_, ui::mm(40)), "cm"));
      ui::put(s.number, x, head);
      s.bar.make(c.parent);
      s.bar.lay(bar, head, h_ - head);
      s.bar.range(LOW, HIGH);
      s.way = ui::block(c.parent, theme::CARD);
      lv_obj_set_style_bg_opa(s.way, LV_OPA_TRANSP, 0);
      lv_obj_set_pos(s.way, bar - ui::mm(2), head);
      lv_obj_set_size(s.way, HeightBar::wide() + ui::mm(2), h_ - head);
      ui::takes_drag(s.way, tessera::Drags::UP_DOWN);
      s.key.make(c.parent);
    }
    paint();
  }
  void on_tick(uint32_t) override { paint(); }
  void on_theme() override {
    for (Side &s : side_) s.bar.again();
    paint();
  }
  void on_drag(const tessera::Drag &d) override {
    using D = tessera::Drag;
    const int i = d.part == side_[1].way;
    Side &s = side_[i];
    if (d.phase == D::DOWN) return void(s.from = own(i));
    if (d.phase == D::MOVE) {
      s.held = std::round(within(i, s.from + (d.from.y - d.at.y) / s.bar.px()));
      ui::detent(d, int(s.held), LOW, HIGH);
      return paint();
    }
    const float to = d.phase != D::UP ? NAN : d.moved ? s.held : std::round(within(i, s.bar.at(d.at.y)));
    s.held = NAN;
    take(i, to);
  }
  void on_tap() override {
    const tessera::Point at = tessera::tap_point();
    if (at.y < h_ - key_h_ - ui::mm(1) || !desk_->known()) return;
    const int i = at.x >= side_[1].x - ui::mm(2);
    if (fits(i)) take(i, std::round(desk_->height));
  }

 private:
  static constexpr int LOW = 55, HIGH = 130;
  struct Side {
    HeightBar bar;
    lv_obj_t *name{}, *number{}, *way{};
    Key key;
    float held = NAN, from = 0;
    int x = 0;
  };
  float own(int i) const { return i ? plugin_->standing() : plugin_->sitting(); }
  // Standing is always higher than sitting.
  float within(int i, float cm) const { return i ? std::clamp(cm, own(0) + 10, float(HIGH)) : std::clamp(cm, float(LOW), own(1) - 10); }
  // The height of now can be this one, and is not yet.
  bool fits(int i) const {
    const float cm = std::round(desk_->height);
    return desk_->known() && within(i, cm) == cm && cm != own(i);
  }
  void take(int i, float cm) {
    if (std::isfinite(cm) && cm != own(i)) plugin_->keep(i, cm);  // once: every write wears the flash
    paint();
  }

  void paint() {
    for (int i = 0; i < 2; ++i) {
      Side &s = side_[i];
      const float cm = std::isfinite(s.held) ? s.held : own(i);
      s.bar.set(cm, cm, cm, cm);
      ui::set_value(s.number, height_text(cm, false), "cm");
      ui::show(s.key.part(), fits(i));
      s.key.fill(theme::TRACK);
      s.key.place(s.x, h_ - key_h_, key_w_, key_h_, tessera::fill(plugin_->text("use_now"), "height", height_text(desk_->known() ? desk_->height : 0, false)));
    }
  }

  DeskHeight *plugin_;
  Desk *desk_{};
  int w_ = 0, h_ = 0, side_w_ = 0, key_w_ = 0, key_h_ = 0;
  Side side_[2];
};

}  // namespace

tessera::Card *heights_window(DeskHeight *plugin) { return new Heights(plugin); }

}  // namespace esphome::desk_height
