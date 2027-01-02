#ifndef __BEDMESH_PANEL_H__
#define __BEDMESH_PANEL_H__

#include "lvgl/lvgl.h"
#include "notify_consumer.h"
#include "websocket_client.h"

#include <mutex>
#include <string>

// The bed mesh as a colour map, with loading, saving and probing of profiles.
class BedMeshPanel : public NotifyConsumer {
 public:
  BedMeshPanel(KWebSocketClient &, std::mutex &, lv_obj_t *parent);
  ~BedMeshPanel();
  void open();  // the menu entry was picked
  void consume(json &j);

 private:
  void refresh();
  void handle(lv_event_t *e);
  static void _handle(lv_event_t *e) {
    static_cast<BedMeshPanel *>(lv_event_get_user_data(e))->handle(e);
  }

  lv_obj_t *button(lv_obj_t *parent, const char *text);
  lv_obj_t *new_popup(const char *title);
  void close_popup();
  void show_calibrate();
  void show_load();
  void show_save();
  void calibrate(bool heat);
  void save();
  bool busy();

  KWebSocketClient &ws;
  lv_obj_t *cont;
  lv_obj_t *map;
  lv_obj_t *side;
  lv_obj_t *info;
  lv_obj_t *load_btn;
  lv_obj_t *save_btn;
  lv_obj_t *calibrate_btn;

  lv_obj_t *popup = NULL;
  lv_obj_t *now_btn = NULL;
  lv_obj_t *heat_btn = NULL;
  lv_obj_t *cancel_btn = NULL;
  lv_obj_t *list = NULL;
  lv_obj_t *name_input = NULL;
  lv_obj_t *keyboard = NULL;
};

#endif
