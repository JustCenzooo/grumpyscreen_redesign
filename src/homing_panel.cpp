#include "homing_panel.h"
#include "state.h"
#include "logger.h"
#include "config.h"
#include "icons.h"
#include "theme.h"

#include <cstdlib>

HomingPanel::HomingPanel(KWebSocketClient &websocket_client, std::mutex &lock)
  : NotifyConsumer(lock)
  , ws(websocket_client)
  , homing_cont(Theme::create_screen(NULL))
  , home_all_btn(homing_cont, Icons::HOME, "Home All", &HomingPanel::_handle_callback, this)
  , home_xy_btn(homing_cont, Icons::HOME, "Home XY", &HomingPanel::_handle_callback, this)
  , y_up_btn(homing_cont, Icons::ARROW_UP, "Y+", &HomingPanel::_handle_callback, this)
  , y_down_btn(homing_cont, Icons::ARROW_DOWN, "Y-", &HomingPanel::_handle_callback, this)
  , x_up_btn(homing_cont, Icons::ARROW_RIGHT, "X+", &HomingPanel::_handle_callback, this)
  , x_down_btn(homing_cont, Icons::ARROW_LEFT, "X-", &HomingPanel::_handle_callback, this)
  , z_up_btn(homing_cont, Icons::Z_CLOSER, "Z+", &HomingPanel::_handle_callback, this)
  , z_down_btn(homing_cont, Icons::Z_FARTHER, "Z-", &HomingPanel::_handle_callback, this)
  , motoroff_btn(homing_cont, Icons::MOTOR_OFF_IMG, "Motors Off", &HomingPanel::_handle_callback, this)
  , back_btn(homing_cont, Icons::BACK, "Back", &HomingPanel::_handle_callback, this)
  // the keys fill whatever the row leaves below the title; the trailing "" is
  // the btnmatrix map terminator
  , distance_selector(homing_cont, "Move Distance (mm)",
		     {".1", ".5", "1", "5", "10", "25", "50", ""}, 2, &HomingPanel::_handle_selector_cb, this)
{
  // Three rounded panels (XY cross, Z, actions) over the distance keys.
  using namespace Theme;
  static lv_coord_t main_col[] = {LV_GRID_FR(36), LV_GRID_FR(16), LV_GRID_FR(12), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t main_row[] = {LV_GRID_FR(1), LV_GRID_CONTENT, LV_GRID_TEMPLATE_LAST};
  static lv_coord_t three[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t one[] = {LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_grid_dsc_array(homing_cont, main_col, main_row);

  auto panel = [this](int column, lv_coord_t *cols) {
    lv_obj_t *p = lv_obj_create(homing_cont);
    lv_obj_set_grid_cell(p, LV_GRID_ALIGN_STRETCH, column, 1, LV_GRID_ALIGN_STRETCH, 0, 1);
    lv_obj_set_grid_dsc_array(p, cols, three);
    lv_obj_set_style_bg_color(p, col(SURFACE), 0);
    lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(p, 0, 0);
    lv_obj_set_style_radius(p, radius_lg(), 0);
    lv_obj_set_style_pad_all(p, gap() * 3 / 2, 0);
    lv_obj_set_style_pad_row(p, gap() * 3 / 2, 0);
    lv_obj_set_style_pad_column(p, gap() * 3 / 2, 0);
    lv_obj_clear_flag(p, LV_OBJ_FLAG_SCROLLABLE);
    return p;
  };
  lv_obj_t *xy = panel(0, three);
  lv_obj_t *z = panel(1, one);

  auto style = [](ButtonContainer &button) {
    button.use_plain();
    lv_obj_t *c = button.get_container();
    lv_obj_set_style_bg_color(c, col(RAISED), 0);
    lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(c, radius_lg(), 0);
    lv_obj_set_style_bg_color(c, theme_primary(), LV_STATE_PRESSED);
  };
  auto key = [&style](ButtonContainer &button, lv_obj_t *parent, int column, int row) {
    style(button);
    lv_obj_t *c = button.get_container();
    lv_obj_set_parent(c, parent);
    lv_obj_set_grid_cell(c, LV_GRID_ALIGN_STRETCH, column, 1, LV_GRID_ALIGN_STRETCH, row, 1);
    button.hide_label();
    lv_obj_add_flag(button.get_button(), LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *label = lv_obj_get_child(c, 1);
    lv_obj_clear_flag(label, LV_OBJ_FLAG_HIDDEN);
    #if LV_FONT_MONTSERRAT_40
    lv_obj_set_style_text_font(label, &lv_font_montserrat_40, 0);
#else
    lv_obj_set_style_text_font(label, scale_font(18), 0);
#endif
  };
  key(y_up_btn, xy, 1, 0);
  key(x_down_btn, xy, 0, 1);
  key(x_up_btn, xy, 2, 1);
  key(y_down_btn, xy, 1, 2);
  key(z_up_btn, z, 0, 0);
  key(z_down_btn, z, 0, 2);

  // homing sits in the middle of the axes it homes
  auto centre = [&style](ButtonContainer &button, lv_obj_t *parent, int column) {
    style(button);
    lv_obj_t *c = button.get_container();
    lv_obj_set_parent(c, parent);
    lv_obj_set_grid_cell(c, LV_GRID_ALIGN_STRETCH, column, 1, LV_GRID_ALIGN_STRETCH, 1, 1);
    lv_obj_set_style_pad_all(c, 0, 0);
    lv_obj_set_style_bg_color(c, theme_primary(), 0);
    lv_obj_set_style_bg_color(c, col(RAISED), LV_STATE_DISABLED);
    lv_obj_set_style_text_color(c, col(ON_PRIMARY), 0);
    lv_obj_set_style_img_recolor(button.get_button(), col(ON_PRIMARY), 0);
    lv_obj_set_style_img_recolor_opa(button.get_button(), LV_OPA_COVER, 0);
  };
  centre(home_xy_btn, xy, 1);
  centre(home_all_btn, z, 0);

  y_up_btn.set_label(LV_SYMBOL_UP "  Y");
  y_down_btn.set_label(LV_SYMBOL_DOWN "  Y");
  x_down_btn.set_label(LV_SYMBOL_LEFT "  X");
  x_up_btn.set_label(LV_SYMBOL_RIGHT "  X");

  // right edge: only Motors Off and Back
  lv_obj_t *side = lv_obj_create(homing_cont);
  lv_obj_set_grid_cell(side, LV_GRID_ALIGN_STRETCH, 2, 1, LV_GRID_ALIGN_STRETCH, 0, 2);
  static lv_coord_t two[] = {(lv_coord_t)scale_r(58), LV_GRID_FR(1), (lv_coord_t)scale_r(58),
    LV_GRID_TEMPLATE_LAST};
  lv_obj_set_grid_dsc_array(side, one, two);
  lv_obj_set_style_bg_opa(side, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(side, 0, 0);
  lv_obj_set_style_pad_all(side, 0, 0);
  lv_obj_set_style_pad_row(side, gap(), 0);
  lv_obj_clear_flag(side, LV_OBJ_FLAG_SCROLLABLE);

  ButtonContainer *actions[] = {&motoroff_btn, &back_btn};
  for (int i = 0; i < 2; i++) {
    style(*actions[i]);
    lv_obj_t *c = actions[i]->get_container();
    lv_obj_set_parent(c, side);
    lv_obj_set_grid_cell(c, LV_GRID_ALIGN_STRETCH, 0, 1, LV_GRID_ALIGN_STRETCH, i * 2, 1);
  }
  motoroff_btn.set_label("Motor Off");

  distance_selector.seat_at_row_bottom();
  lv_obj_t *dist = distance_selector.get_container();
  lv_obj_set_grid_cell(dist, LV_GRID_ALIGN_STRETCH, 0, 2, LV_GRID_ALIGN_END, 1, 1);
  lv_obj_set_style_bg_opa(dist, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(dist, 0, 0);
  lv_obj_set_style_border_width(distance_selector.get_selector(), 0, 0);
  lv_obj_set_style_bg_opa(distance_selector.get_selector(), LV_OPA_TRANSP, 0);
  lv_obj_set_style_text_color(distance_selector.get_label(), col(TEXT_DIM), 0);

  ws.register_notify_update(this);
}

HomingPanel::~HomingPanel() {
}

void HomingPanel::update_homing_controls(const std::string &homed_axes) {
  const bool x_axis_homed = homed_axes.find("x") != std::string::npos;
  const bool y_axis_homed = homed_axes.find("y") != std::string::npos;
  const bool z_axis_homed = homed_axes.find("z") != std::string::npos;

  if (x_axis_homed && y_axis_homed && z_axis_homed) {
    home_all_btn.disable();
    home_xy_btn.disable();
  } else {
    home_all_btn.enable();
    home_xy_btn.enable();
  }

  if (x_axis_homed) {
    x_up_btn.enable();
    x_down_btn.enable();
  } else {
    x_up_btn.disable();
    x_down_btn.disable();
  }

  if (y_axis_homed) {
    y_up_btn.enable();
    y_down_btn.enable();
  } else {
    y_up_btn.disable();
    y_down_btn.disable();
  }

  if (z_axis_homed) {
    z_up_btn.enable();
    z_down_btn.enable();
  } else {
    z_up_btn.disable();
    z_down_btn.disable();
  }
}

void HomingPanel::consume(json &j) {
  std::lock_guard<std::mutex> lock(lv_lock);
  auto v = j["/params/0/toolhead/homed_axes"_json_pointer];
  if (!v.is_null()) {
    std::string homed_axes = v.template get<std::string>();

    LOG_DEBUG("homed_axes is {}", homed_axes);

    update_homing_controls(homed_axes);
  }

  json &pstat_state = j["/params/0/print_stats/state"_json_pointer];
  if (!pstat_state.is_null()) {
    if (pstat_state.template get<std::string>() == "printing") {
      lv_obj_move_background(homing_cont);
    } else if (pstat_state.template get<std::string>() == "paused") {
      home_all_btn.disable();
      home_xy_btn.disable();
      motoroff_btn.disable();
    } else {
      home_all_btn.enable();
      home_xy_btn.enable();
      motoroff_btn.enable();
    }
  }
}

lv_obj_t *HomingPanel::get_container() {
  return homing_cont;
}

void HomingPanel::foreground() {
  auto v = State::get_instance()->get_data("/printer_state/toolhead/homed_axes"_json_pointer);
  if (!v.is_null()) {
    std::string homed_axes = v.template get<std::string>();

    update_homing_controls(homed_axes);
  }

  const char *invert_env = std::getenv("INVERT_Z_ICON");
  const bool inverted = invert_env != nullptr
      ? std::string(invert_env) == "true"
      : Config::get_instance()->get<bool>("/ui/invert_z_icon");

  // Z+ moves the bed down unless the icons are configured the other way round
  z_up_btn.set_label(inverted ? LV_SYMBOL_UP "  Z" : LV_SYMBOL_DOWN "  Z");
  z_down_btn.set_label(inverted ? LV_SYMBOL_DOWN "  Z" : LV_SYMBOL_UP "  Z");
  lv_obj_set_grid_cell(z_up_btn.get_container(), LV_GRID_ALIGN_STRETCH, 0, 1,
                       LV_GRID_ALIGN_STRETCH, inverted ? 0 : 2, 1);
  lv_obj_set_grid_cell(z_down_btn.get_container(), LV_GRID_ALIGN_STRETCH, 0, 1,
                       LV_GRID_ALIGN_STRETCH, inverted ? 2 : 0, 1);

  lv_obj_move_foreground(homing_cont);
}

void HomingPanel::background() {
  lv_obj_move_background(homing_cont);
}

void HomingPanel::handle_callback(lv_event_t *event) {
  lv_obj_t *btn = lv_event_get_current_target(event);  
  if (btn == back_btn.get_container()) {
    background();
    return;
  }
  const char * distance = lv_btnmatrix_get_btn_text(distance_selector.get_selector(),
						    distance_selector.get_selected_idx());
  if (btn == home_all_btn.get_container()) {
    if (!home_all_btn.start_pressed_transition(2000)) {
      return;
    }
    LOG_DEBUG("home all pressed");
    ws.gcode_script("G28");
  } else if (btn == home_xy_btn.get_container()) {
    if (!home_xy_btn.start_pressed_transition(2000)) {
      return;
    }
    LOG_DEBUG("home xy pressed");
    ws.gcode_script("G28 X Y");
  } else if (btn == y_up_btn.get_container()) {
    LOG_DEBUG("y up pressed");
    ws.gcode_script(fmt::format("_CLIENT_LINEAR_MOVE Y={} F=7800", distance));
  } else if (btn == y_down_btn.get_container()) {
    LOG_DEBUG("y down pressed");
    ws.gcode_script(fmt::format("_CLIENT_LINEAR_MOVE Y=-{} F=7800", distance));
  } else if (btn == x_up_btn.get_container()) {
    LOG_DEBUG("x up pressed");
    ws.gcode_script(fmt::format("_CLIENT_LINEAR_MOVE X={} F=7800", distance));
  } else if (btn == x_down_btn.get_container()) {
    LOG_DEBUG("x down pressed");
    ws.gcode_script(fmt::format("_CLIENT_LINEAR_MOVE X=-{} F=7800", distance));
  } else if (btn == z_up_btn.get_container()) {
    LOG_DEBUG("z up pressed");
    ws.gcode_script(fmt::format("_CLIENT_LINEAR_MOVE Z={} F=600", distance));
  } else if (btn == z_down_btn.get_container()) {
    LOG_DEBUG("z down pressed");
    ws.gcode_script(fmt::format("_CLIENT_LINEAR_MOVE Z=-{} F=600", distance));
  } else if (btn == motoroff_btn.get_container()) {
    if (!motoroff_btn.start_pressed_transition(1000)) {
      return;
    }
    LOG_DEBUG("motor off pressed");
    ws.gcode_script("M84");
  } else {
    LOG_DEBUG("Unknown action button pressed");
  }
}

void HomingPanel::handle_selector_cb(lv_event_t *event) {
  lv_obj_t * obj = lv_event_get_target(event);
  uint32_t idx = lv_btnmatrix_get_selected_btn(obj);
  distance_selector.set_selected_idx(idx);
  LOG_DEBUG("selector move distance index {}", idx);
}
