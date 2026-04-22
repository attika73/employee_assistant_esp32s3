#pragma once

#include "esp_err.h"
#include "lvgl.h"

esp_err_t bsp_board_init(void);
esp_err_t bsp_display_init(void);
esp_err_t bsp_touch_init(void);
esp_err_t bsp_audio_init(void);

lv_display_t *bsp_board_get_display(void);
