#ifndef __SENSOR_CONTAINER_H__
#define __SENSOR_CONTAINER_H__

#include "websocket_client.h"
#include "numpad.h"
#include "lvgl/lvgl.h"

#include <ctime>

class SensorContainer {
 public:
  SensorContainer(KWebSocketClient &c,
		  lv_obj_t *parent,
		  const void *img,
		  const char *text,
		  lv_color_t color,
		  bool editable,
		  bool show_target,
		  Numpad &np,
		  std::string name,
		  lv_obj_t *chart,
		  lv_chart_series_t *chart_series);

  ~SensorContainer();

  lv_obj_t *get_sensor();
  // Lay the reading out as a card: name, large value, progress bar.
  // compact keeps name, value and target on one line, for a header strip
  void use_card(bool compact = false);
  // tapping the card runs `cb`; setting the temperature moves to the target pill
  void on_card_tap(lv_event_cb_t cb, void *user_data);
  void set_enabled(bool enabled);
  void update_target(int new_target);
  void update_value(int new_value);
  void update_series(int value);
#ifndef COSMOS
  // follow another object, e.g. the extruder panel switching extruder
  void set_id(const std::string &name, const char *text);
#endif
  void handle_edit(lv_event_t *event);

  static void _handle_edit(lv_event_t *event) {
    SensorContainer *panel = (SensorContainer*)event->user_data;
    panel->handle_edit(event);
  };

 private:
  KWebSocketClient &ws;
  lv_obj_t *sensor_cont;
  lv_obj_t *sensor_img;
  lv_obj_t *sensor_label;
  lv_obj_t *value_label;
  int value;
  lv_obj_t *divider_label;
  lv_obj_t *target_label;
  lv_obj_t *bar = NULL;
  void update_bar();
  void show_readings();
  int target;
  Numpad &numpad;
  std::string id;
  lv_obj_t *chart;
  lv_chart_series_t *series;
  bool series_seeded = false;
  std::time_t last_updated_ts;
  
};

#endif // __SENSOR_CONTAINER_H__
