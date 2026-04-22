#include "bsp_board.h"
#include "esp_log.h"

static const char *TAG = "bsp_audio";

esp_err_t bsp_audio_init(void)
{
    /*
     * Placeholder for later audio bring-up.
     * The board BSP depends on espressif/esp_codec_dev, so audio support exists
     * in the stack, but this starter repo keeps audio out of the critical path
     * for first boot success.
     */
    ESP_LOGI(TAG, "Audio init placeholder");
    return ESP_OK;
}
