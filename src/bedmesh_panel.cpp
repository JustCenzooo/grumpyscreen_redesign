#include "bedmesh_panel.h"
#include "print_panel.h"
#include "state.h"
#include "theme.h"
#include <fmt/format.h>

#include <algorithm>
#include <cmath>

using namespace Theme;

static lv_obj_t *plain(lv_obj_t *parent) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_radius(o, radius_lg(), 0);
  lv_obj_set_style_bg_color(o, col(SURFACE), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_all(o, gap(), 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  return o;
}

BedMeshPanel::BedMeshPanel(KWebSocketClient &c, std::mutex &l, lv_obj_t *parent)
  : NotifyConsumer(l)
  , ws(c)
  , cont(plain(parent))
  , map(plain(cont))
  , side(plain(cont))
  , info(lv_label_create(side))
{
  lv_obj_set_size(cont, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(cont, col(BG), 0);
  lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(cont, gap(), 0);

  lv_obj_set_height(map, LV_PCT(100));
  lv_obj_set_flex_grow(map, 5);

  lv_obj_set_height(side, LV_PCT(100));
  lv_obj_set_flex_grow(side, 2);
  lv_obj_set_flex_flow(side, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(side, gap(), 0);
  lv_obj_set_width(info, LV_PCT(100));
  lv_obj_set_flex_grow(info, 1);

  load_btn = button(side, "Load");
  save_btn = button(side, "Save");
  calibrate_btn = button(side, "Calibrate");

  ws.register_notify_update(this);
}

lv_obj_t *BedMeshPanel::button(lv_obj_t *parent, const char *text) {
  lv_obj_t *b = lv_btn_create(parent);
  lv_obj_set_size(b, LV_PCT(100), scale_r(42));
  lv_obj_set_style_bg_color(b, col(RAISED), 0);
  lv_obj_set_style_radius(b, radius_lg(), 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_bg_color(b, theme_primary(), LV_STATE_PRESSED);
  lv_obj_t *label = lv_label_create(b);
  lv_label_set_text(label, text);
  lv_obj_set_style_text_color(label, col(TEXT), 0);
  lv_obj_center(label);
  lv_obj_add_event_cb(b, &BedMeshPanel::_handle, LV_EVENT_CLICKED, this);
  return b;
}

// covers this page only, so the left menu and Stop stay reachable
lv_obj_t *BedMeshPanel::new_popup(const char *title) {
  close_popup();
  popup = plain(cont);
  lv_obj_add_flag(popup, LV_OBJ_FLAG_IGNORE_LAYOUT);
  lv_obj_set_size(popup, LV_PCT(100), LV_PCT(100));
  lv_obj_center(popup);
  lv_obj_set_flex_flow(popup, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(popup, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(popup, gap(), 0);
  lv_obj_t *label = lv_label_create(popup);
  lv_label_set_text(label, title);
  return popup;
}

void BedMeshPanel::close_popup() {
  if (popup != NULL) {
    lv_obj_add_flag(popup, LV_OBJ_FLAG_HIDDEN);
    lv_obj_del_async(popup);  // often called from one of its own buttons
  }
  popup = now_btn = heat_btn = cancel_btn = list = name_input = keyboard = NULL;
}

bool BedMeshPanel::busy() {
  if (!PrintPanel::printer_busy()) {
    return false;
  }
  close_popup();
  lv_label_set_text(info, "Printer is busy");
  return true;
}

void BedMeshPanel::show_calibrate() {
  new_popup("Calibrate bed mesh");
  now_btn = button(popup, "Calibrate now");
  heat_btn = button(popup, "Heat 140 / 60, then calibrate");
  cancel_btn = button(popup, "Cancel");
  for (lv_obj_t *b : {now_btn, heat_btn, cancel_btn}) {
    lv_obj_set_width(b, LV_PCT(70));
  }
}

void BedMeshPanel::show_load() {
  new_popup("Saved meshes");
  list = plain(popup);
  lv_obj_set_width(list, LV_PCT(70));
  lv_obj_set_flex_grow(list, 1);
  lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(list, gap(), 0);
  const json profiles = State::get_instance()->get_data(
      "/printer_state/bed_mesh/profiles"_json_pointer);
  if (profiles.is_object() && !profiles.empty()) {
    for (const auto &item : profiles.items()) {
      button(list, item.key().c_str());
    }
  } else {
    lv_label_set_text(lv_label_create(list), "Nothing saved yet");
  }
  cancel_btn = button(popup, "Cancel");
  lv_obj_set_width(cancel_btn, LV_PCT(70));
}

void BedMeshPanel::show_save() {
  new_popup("Name, then OK (Klipper restarts)");
  name_input = lv_textarea_create(popup);
  lv_textarea_set_one_line(name_input, true);
  lv_textarea_set_max_length(name_input, 24);
  // only characters that are safe in a config section name
  lv_textarea_set_accepted_chars(name_input,
      "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-");
  lv_textarea_set_placeholder_text(name_input, "mesh name");
  lv_obj_set_width(name_input, LV_PCT(100));
  keyboard = lv_keyboard_create(popup);
  lv_keyboard_set_textarea(keyboard, name_input);
  lv_obj_set_width(keyboard, LV_PCT(100));
  lv_obj_set_flex_grow(keyboard, 1);
  lv_obj_add_event_cb(keyboard, &BedMeshPanel::_handle, LV_EVENT_READY, this);
  lv_obj_add_event_cb(keyboard, &BedMeshPanel::_handle, LV_EVENT_CANCEL, this);
}

void BedMeshPanel::calibrate(bool heat) {
  close_popup();
  if (heat) {
    // heat first, probe, then switch the heaters off again
    ws.gcode_script("M140 S60\nM104 S140\nM190 S60\nM109 S140\nG28\n"
                    "BED_MESH_CALIBRATE\nM104 S0\nM140 S0");
  } else {
    ws.gcode_script("G28\nBED_MESH_CALIBRATE");
  }
}

void BedMeshPanel::save() {
  const std::string name = lv_textarea_get_text(name_input);
  if (name.empty() || busy()) {
    return;
  }
  close_popup();
  ws.gcode_script(fmt::format("BED_MESH_PROFILE SAVE=\"{}\"\nSAVE_CONFIG", name));
}

void BedMeshPanel::handle(lv_event_t *e) {
  const lv_event_code_t code = lv_event_get_code(e);
  if (code == LV_EVENT_READY) {
    save();
    return;
  }
  if (code == LV_EVENT_CANCEL) {
    close_popup();
    return;
  }

  lv_obj_t *b = lv_event_get_current_target(e);
  if (b == cancel_btn) {
    close_popup();
  } else if (busy()) {
    return;
  } else if (b == load_btn) {
    show_load();
  } else if (b == save_btn) {
    const json m = State::get_instance()->get_data(
        "/printer_state/bed_mesh/probed_matrix"_json_pointer);
    if (m.is_array() && !m.empty() && m[0].is_array() && !m[0].empty()) {
      show_save();
    } else {
      lv_label_set_text(info, "Nothing to save");
    }
  } else if (b == calibrate_btn) {
    show_calibrate();
  } else if (b == now_btn || b == heat_btn) {
    calibrate(b == heat_btn);
  } else if (list != NULL && lv_obj_get_parent(b) == list) {
    const std::string name = lv_label_get_text(lv_obj_get_child(b, 0));
    close_popup();
    ws.gcode_script(fmt::format("BED_MESH_PROFILE LOAD=\"{}\"", name));
  }
}

BedMeshPanel::~BedMeshPanel() {
  ws.unregister_notify_update(this);
}

void BedMeshPanel::consume(json &j) {
  if (j.value("/params/0/bed_mesh"_json_pointer, json()).is_null()) {
    return;
  }
  std::lock_guard<std::mutex> lock(lv_lock);
  refresh();
}

void BedMeshPanel::open() {
  close_popup();
  refresh();
}

void BedMeshPanel::refresh() {
  lv_obj_clean(map);

  const json m = State::get_instance()->get_data(
      "/printer_state/bed_mesh/probed_matrix"_json_pointer);
  if (!m.is_array() || m.empty() || !m[0].is_array() || m[0].empty()) {
    lv_label_set_text(info, "No mesh loaded");
    return;
  }

  const int rows = m.size();
  const int columns = m[0].size();
  double low = 1e9, high = -1e9;
  for (const auto &row : m) {
    for (const auto &v : row) {
      low = std::min(low, v.get<double>());
      high = std::max(high, v.get<double>());
    }
  }
  const double peak = std::max({std::fabs(low), std::fabs(high), 0.001});

  lv_obj_update_layout(cont);
  const lv_coord_t w = lv_obj_get_content_width(map) / columns;
  const lv_coord_t h = lv_obj_get_content_height(map) / rows;
  for (int y = 0; y < rows; y++) {
    for (int x = 0; x < columns && x < (int)m[y].size(); x++) {
      const double z = m[y][x].get<double>();
      lv_obj_t *cell = lv_obj_create(map);
      lv_obj_remove_style_all(cell);
      lv_obj_set_size(cell, w - 2, h - 2);
      // row 0 is the front of the bed, drawn at the bottom
      lv_obj_set_pos(cell, x * w, (rows - 1 - y) * h);
      const lv_color_t end = lv_palette_main(z >= 0 ? LV_PALETTE_RED : LV_PALETTE_BLUE);
      const uint8_t mix = static_cast<uint8_t>(std::fabs(z) / peak * 255);
      lv_obj_set_style_bg_color(cell, lv_color_mix(end, col(RAISED), mix), 0);
      lv_obj_set_style_bg_opa(cell, LV_OPA_COVER, 0);
      lv_obj_set_style_radius(cell, 4, 0);
      if (columns <= 9 && rows <= 9) {
        lv_obj_t *t = lv_label_create(cell);
        lv_label_set_text(t, fmt::format("{:.2f}", z).c_str());
#if LV_FONT_MONTSERRAT_14
        lv_obj_set_style_text_font(t, &lv_font_montserrat_14, 0);
#endif
        lv_obj_center(t);
      }
    }
  }

  lv_label_set_text(info, fmt::format("{}x{}\nMin {:.3f}\nMax {:.3f}\nRange {:.3f}",
                                      columns, rows, low, high, high - low).c_str());
}

