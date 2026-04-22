#include "bsp_board.h"
#include "esp_log.h"

static const char *TAG = "bsp_touch";

esp_err_t bsp_touch_init(void)
{
    /*
     * The official Waveshare BSP handles display-related resources,
     * including LVGL/touch setup for this board.
     * Keep this wrapper for later calibration or gesture customization.
     */
    ESP_LOGI(TAG, "Touch is initialized by the Waveshare BSP");
    return ESP_OK;
}
