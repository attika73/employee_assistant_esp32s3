#include "bsp_board.h"

esp_err_t bsp_board_init(void)
{
    ESP_ERROR_CHECK(bsp_display_init());
    ESP_ERROR_CHECK(bsp_touch_init());
    return ESP_OK;
}
