#include "tile_card.h"

#include <algorithm>
#include <cstring>
#include <string>

namespace esphome::tile_card {

using tessera::Font;
namespace ui = tessera::ui;

// Icon of Tessera's set for the entity's domain, used when the tile's Icon option is Automatic.
static uint32_t icon_of(const std::string &domain) {
  if (domain == "light") return 0xF0335;          // lightbulb
  if (domain == "fan") return 0xF0210;            // fan
  if (domain == "humidifier") return 0xF1099;     // air-humidifier
  if (domain == "automation") return 0xF0BC2;     // script-text
  if (domain == "remote") return 0xF0454;         // remote
  return 0xF0521;                                 // toggle-switch
}

// The Icon option's choices, by Material Design Icons name; every one is in Tessera's icon set.
struct IconChoice { const char *name; uint32_t codepoint; };
static constexpr IconChoice ICON_CHOICES[] = {
  {"led-strip-variant", 0xF1051},
  {"outdoor-lamp", 0xF1054},
  {"lightbulb", 0xF0335},
  {"lightbulb-group", 0xF1253},
  {"ceiling-light", 0xF0769},
  {"lamp", 0xF06B5},
  {"floor-lamp", 0xF08DD},
  {"spotlight-beam", 0xF04C9},
  {"flash", 0xF0241},
  {"lightning-bolt", 0xF140B},
  {"fan", 0xF0210},
  {"power", 0xF0425},
  {"power-plug", 0xF06A5},
  {"toggle-switch", 0xF0521},
};

static uint32_t icon_picked(const char *name, const std::string &domain) {
  if (name && name[0] && std::strcmp(name, "auto") != 0)
    for (const auto &choice : ICON_CHOICES)
      if (std::strcmp(name, choice.name) == 0) return choice.codepoint;
  return icon_of(domain);
}

// A big card: an icon tile and a switch at the top, the name large at the bottom with On or Off under it. The whole card
// fills with the screen's blue while on. A short tile lays the same parts out in one row. A tap toggles the entity.
class CardTile : public tessera::Tile {
 public:
  explicit CardTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    columns_ = c.columns ? c.columns : 1;
    rows_ = c.rows ? c.rows : 1;
    entity_ = c.entity ? c.entity : "";
    const auto dot = entity_.find('.');
    domain_ = dot == std::string::npos ? std::string() : entity_.substr(0, dot);
    chosen_name_ = c.name ? c.name : "";

    panel_ = ui::block(c.parent, theme::ACCENT);
    tile_ = ui::block(panel_, theme::ACCENT_TINT);
    icon_ = ui::label(tile_, Font::ICON, theme::ACCENT);
    ui::set_text(icon_, ui::icon(icon_picked(c.options["icon"] | "auto", domain_)));
    track_ = ui::block(panel_, theme::PANEL_TOGGLE_OFF);
    knob_ = ui::block(track_, theme::KNOB);
    name_ = ui::label(panel_, Font::TITLE, theme::INK);
    state_ = ui::label(panel_, Font::BODY, theme::MUTED);
    hint_ = ui::label(panel_, Font::BODY, theme::MUTED);
    lv_obj_set_style_radius(track_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_radius(knob_, LV_RADIUS_CIRCLE, 0);
    place();
    paint();
  }

  void on_state(JsonObjectConst data) override {
    if (data["wait"].is<const char *>()) {
      known_ = false;
      on_ = false;
    } else {
      const char *state = data["state"] | "";
      on_ = std::strcmp(state, "on") == 0;
      known_ = on_ || std::strcmp(state, "off") == 0;
    }
    reported_name_ = data["name"] | "";
    place();
    paint();
  }

  void on_theme() override { paint(); }

  void on_tap() override {
    if (entity_.empty() || domain_.empty() || !known_) return;
    on_ = !on_;
    place_knob();
    paint();
    const std::string service = domain_ + ".toggle";
    tessera::action(service.c_str(), entity_);
  }

 private:
  std::string name() const {
    const std::string name = !chosen_name_.empty() ? chosen_name_ : reported_name_;
    return name.empty() ? plugin_->text("choose") : name;
  }

  void place() {
    lv_obj_set_pos(panel_, 0, 0);
    lv_obj_set_size(panel_, width_, height_);
    lv_obj_set_style_radius(panel_, ui::px(12), 0);

    const int pad = ui::px(8);
    const int gap = ui::px(6);
    const int body_h = std::max(1, ui::line_height(Font::BODY));
    const int title_h = std::max(1, ui::line_height(Font::TITLE));

    track_h_ = ui::px(24);
    track_w_ = ui::px(44);
    knob_pad_ = std::max(1, ui::px(3));
    knob_size_ = std::max(4, track_h_ - 2 * knob_pad_);
    lv_obj_set_size(track_, track_w_, track_h_);
    lv_obj_set_size(knob_, knob_size_, knob_size_);

    // Tall enough for the card: icon tile and switch on top, the name and its state below them.
    const int card_tile = std::clamp(std::min(width_, height_) * 34 / 100, ui::px(34), ui::px(60));
    const bool card = height_ >= pad * 2 + card_tile + gap + title_h + body_h;

    if (card) {
      tile_size_ = card_tile;
      lv_obj_set_pos(tile_, pad, pad);
      lv_obj_set_pos(track_, std::max(pad, width_ - pad - track_w_), pad + (tile_size_ - track_h_) / 2);

      // The name takes the large words when the card is two columns wide and the name fits.
      Font name_font = Font::TITLE;
      const int text_w = std::max(1, width_ - 2 * pad);
      const int head_h = ui::line_height(Font::HEADLINE);
      if (columns_ >= 2 && head_h > 0 && ui::text_width(name(), Font::HEADLINE) <= text_w &&
          height_ >= pad * 2 + tile_size_ + gap + head_h + body_h)
        name_font = Font::HEADLINE;
      ui::set_font(name_, name_font);
      const int name_h = std::max(1, ui::line_height(name_font));

      // From the bottom up: the hint (when there is room for it), the state, the name.
      int y = height_ - pad;
      const bool hint = rows_ >= 2 && y - body_h * 2 - name_h >= pad + tile_size_ + gap;
      if (hint) {
        y -= body_h;
        lv_obj_set_pos(hint_, pad, y);
        lv_obj_set_size(hint_, text_w, body_h);
      }
      lv_obj_set_style_opa(hint_, hint ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
      y -= body_h;
      lv_obj_set_pos(state_, pad, y);
      lv_obj_set_size(state_, text_w, body_h);
      y -= name_h;
      lv_obj_set_pos(name_, pad, y);
      lv_obj_set_size(name_, text_w, name_h);
    } else {
      // A short tile: the icon tile, the name over its state, and the switch, in one row.
      tile_size_ = std::clamp(height_ - 2 * pad, ui::px(24), ui::px(44));
      lv_obj_set_pos(tile_, pad, (height_ - tile_size_) / 2);
      const int switch_x = std::max(pad, width_ - pad - track_w_);
      lv_obj_set_pos(track_, switch_x, (height_ - track_h_) / 2);
      ui::set_font(name_, Font::TITLE);
      const int text_x = pad + tile_size_ + gap;
      const int text_w = std::max(1, switch_x - gap - text_x);
      const int block = title_h + body_h;
      const int top = std::max(0, (height_ - block) / 2);
      lv_obj_set_pos(name_, text_x, top);
      lv_obj_set_size(name_, text_w, title_h);
      lv_obj_set_pos(state_, text_x, top + title_h);
      lv_obj_set_size(state_, text_w, body_h);
      lv_obj_set_style_opa(hint_, LV_OPA_TRANSP, 0);
    }
    lv_obj_set_size(tile_, tile_size_, tile_size_);
    lv_obj_set_style_radius(tile_, std::max(ui::px(6), tile_size_ * 28 / 100), 0);
    lv_obj_center(icon_);
    place_knob();
  }

  void place_knob() {
    if (!knob_) return;
    lv_obj_set_pos(knob_, on_ ? track_w_ - knob_size_ - knob_pad_ : knob_pad_, knob_pad_);
  }

  void paint() {
    const bool lit = known_ && on_;
    ui::set_text(name_, name());
    ui::set_text(state_, plugin_->text(!known_ ? "unavailable" : on_ ? "on" : "off"));
    ui::set_text(hint_, plugin_->text(on_ ? "tap_off" : "tap_on"));

    // On: the card in the screen's blue, a light tile and switch on it, its words in the colour Tessera puts on blue.
    // Off: the tile's own card, a pale blue tile, the switch grey.
    lv_obj_set_style_bg_opa(panel_, lit ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_color(panel_, ui::color(theme::ACCENT), 0);
    lv_obj_set_style_bg_color(tile_, ui::color(lit ? theme::CARD : known_ ? theme::ACCENT_TINT : theme::TRACK), 0);
    ui::set_color(icon_, known_ ? theme::ACCENT : theme::OFF);
    ui::set_color(name_, lit ? theme::ON_ACCENT : theme::INK);
    ui::set_color(state_, lit ? theme::ON_ACCENT : theme::MUTED);
    ui::set_color(hint_, lit ? theme::ON_ACCENT : theme::MUTED);
    lv_obj_set_style_bg_color(track_, ui::color(lit ? theme::ON_ACCENT : theme::PANEL_TOGGLE_OFF), 0);
    lv_obj_set_style_bg_color(knob_, ui::color(lit ? theme::ACCENT : theme::KNOB), 0);
  }

  const tessera::Plugin *plugin_;
  std::string entity_, domain_, chosen_name_, reported_name_;
  bool on_ = false, known_ = false;
  int width_ = 0, height_ = 0, columns_ = 1, rows_ = 1;
  int tile_size_ = 0, track_w_ = 0, track_h_ = 0, knob_size_ = 0, knob_pad_ = 0;
  lv_obj_t *panel_{}, *tile_{}, *icon_{}, *track_{}, *knob_{}, *name_{}, *state_{}, *hint_{};
};

void TileCard::setup() {
  add_tile("card", [this]() { return new CardTile(this); });
}

}  // namespace esphome::tile_card
