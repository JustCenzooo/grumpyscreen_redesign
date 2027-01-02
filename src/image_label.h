#ifndef __IMAGE_LABEL_H__
#define __IMAGE_LABEL_H__

#include "lvgl/lvgl.h"

// A readout chip: an icon and a value in a card. The card takes whatever cell
// its parent gives it and the icon sizes itself to that.
class ImageLabel {
 public:
  ImageLabel(lv_obj_t *parent, const void *img, const char *value);
  ~ImageLabel();

  lv_obj_t *get_container();
  // Show a temperature as a card: name, large value, target and a bar.
  // update_label() then takes "value" or "value / target".
  void use_card(const char *name, lv_color_t color, int full_scale, bool has_target = true);
  void update_label(const char *value);

 private:
  lv_obj_t *cont;
  lv_obj_t *image;
  lv_obj_t *label;
  lv_obj_t *target_label = NULL;
  lv_obj_t *bar = NULL;
  int scale = 100;
  bool shows_target = true;
};

#endif // __IMAGE_LABEL_H__
