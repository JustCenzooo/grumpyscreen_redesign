#include "image_label.h"
#include "theme.h"
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <string>

using namespace Theme;

ImageLabel::ImageLabel(lv_obj_t *parent, const void *img, const char *value)
  : cont(lv_obj_create(parent))
  , image(lv_img_create(cont))
  , label(lv_label_create(cont))
{
  // a chip: icon, a gap, then the value taking the rest of the card
  lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);
  // the card's hairline included: these readouts have always been framed
  lv_obj_add_style(cont, &styles().card, 0);
  lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(cont, gap(), 0);

  // the icon is sized to the card's content height once the card knows it
  lv_img_set_src(image, img);
  style_icon(image);
  lv_obj_add_event_cb(cont, fit_first_icon, LV_EVENT_SIZE_CHANGED, NULL);

  lv_label_set_text(label, value);
  lv_obj_set_flex_grow(label, 1);
  lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_RIGHT, 0);
  lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
}

ImageLabel::~ImageLabel() {
  if (cont != NULL) {
    lv_obj_del(cont);
    cont = NULL;
  }
}

lv_obj_t *ImageLabel::get_container() {
  return cont;
}

void ImageLabel::use_card(const char *name, lv_color_t color, int full_scale, bool has_target) {
  scale = full_scale;
  shows_target = has_target;
  lv_obj_add_flag(image, LV_OBJ_FLAG_HIDDEN);
  lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_all(cont, gap(), 0);
  lv_obj_set_style_pad_row(cont, 0, 0);

  lv_obj_t *title = lv_label_create(cont);
  lv_label_set_text(title, name);
  lv_obj_set_style_text_color(title, col(TEXT_DIM), 0);
  lv_obj_move_to_index(title, 0);

  lv_obj_set_flex_grow(label, 0);
  lv_obj_set_width(label, LV_SIZE_CONTENT);
  lv_obj_set_style_text_font(label, scale_font(18), 0);

  target_label = lv_label_create(cont);
  lv_obj_set_style_text_color(target_label, col(TEXT_DIM), 0);

  bar = lv_bar_create(cont);
  lv_obj_set_size(bar, LV_PCT(100), scale_r(4));
  lv_obj_set_style_bg_color(bar, col(RAISED), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(bar, color, LV_PART_INDICATOR);

  const std::string current = lv_label_get_text(label);
  update_label(current.c_str());
}

void ImageLabel::update_label(const char *v) {
  if (bar != NULL) {
    int value = 0, target = 0;
    if (std::sscanf(v, "%d / %d", &value, &target) < 1) {
      return;  // already formatted, or no reading yet
    }
    const std::string shown = std::to_string(value) + "°";
    const std::string wanted = target > 0 ? "Set " + std::to_string(target) + "°" : (shows_target ? "Off" : " ");
    set_label_if_changed(label, shown.c_str());
    set_label_if_changed(target_label, wanted.c_str());
    const int full = target > 0 ? target : scale;
    lv_bar_set_value(bar, std::max(0, std::min(value, full)) * 100 / full, LV_ANIM_OFF);
    return;
  }
  if (std::strcmp(v, lv_label_get_text(label)) != 0) {
    lv_label_set_text(label, v);
  }
}
