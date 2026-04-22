#include "bsp_board.h"
#include "esp_log.h"
#include "esp32_s3_touch_amoled_1_75.h"

static const char *TAG = "bsp_display";
static lv_display_t *s_display = NULL;

esp_err_t bsp_display_init(void)
{
    if (s_display) {
        return ESP_OK;
    }

    /*
     * Waveshare's BSP initializes the panel and LVGL for this board.
     * The public docs/examples explicitly mention bsp_display_start(),
     * bsp_display_lock(), bsp_display_unlock(), and bsp_display_backlight_on().
     */
    s_display = bsp_display_start();
    if (s_display == NULL) {
        ESP_LOGE(TAG, "bsp_display_start() returned NULL");
        return ESP_FAIL;
    }

    bsp_display_backlight_on();
    ESP_LOGI(TAG, "Display + LVGL started");
    return ESP_OK;
}

lv_display_t *bsp_board_get_display(void)
{
    return s_display;
}
