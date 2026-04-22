#include "ui.h"
#include "bsp_board.h"
#include "esp_log.h"
#include "esp32_s3_touch_amoled_1_75.h"
#include "lvgl.h"
#include <stdbool.h>

static const char *TAG = "ui";

static lv_obj_t *s_wifi_value;
static lv_obj_t *s_mqtt_value;
static lv_obj_t *s_status_value;

static void create_main_screen(void)
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x101418), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    lv_obj_t *panel = lv_obj_create(scr);
    lv_obj_set_size(panel, 360, 360);
    lv_obj_center(panel);
    lv_obj_set_style_radius(panel, 180, 0);
    lv_obj_set_style_bg_color(panel, lv_color_hex(0x1B2229), 0);
    lv_obj_set_style_border_width(panel, 2, 0);
    lv_obj_set_style_border_color(panel, lv_color_hex(0x4A90E2), 0);
    lv_obj_set_style_pad_all(panel, 24, 0);

    lv_obj_t *title = lv_label_create(panel);
    lv_label_set_text(title, "Employee Assistant");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);

    lv_obj_t *subtitle = lv_label_create(panel);
    lv_label_set_text(subtitle, "ESP32-S3 + LVGL + MQTT");
    lv_obj_align_to(subtitle, title, LV_ALIGN_OUT_BOTTOM_MID, 0, 8);
    lv_obj_set_style_text_color(subtitle, lv_color_hex(0xB8C2CC), 0);

    lv_obj_t *wifi_label = lv_label_create(panel);
    lv_label_set_text(wifi_label, "Wi-Fi:");
    lv_obj_align(wifi_label, LV_ALIGN_LEFT_MID, 20, -30);

    s_wifi_value = lv_label_create(panel);
    lv_label_set_text(s_wifi_value, "disconnected");
    lv_obj_align_to(s_wifi_value, wifi_label, LV_ALIGN_OUT_RIGHT_MID, 12, 0);

    lv_obj_t *mqtt_label = lv_label_create(panel);
    lv_label_set_text(mqtt_label, "MQTT:");
    lv_obj_align(mqtt_label, LV_ALIGN_LEFT_MID, 20, 10);

    s_mqtt_value = lv_label_create(panel);
    lv_label_set_text(s_mqtt_value, "stopped");
    lv_obj_align_to(s_mqtt_value, mqtt_label, LV_ALIGN_OUT_RIGHT_MID, 12, 0);

    lv_obj_t *status_label = lv_label_create(panel);
    lv_label_set_text(status_label, "Status:");
    lv_obj_align(status_label, LV_ALIGN_LEFT_MID, 20, 50);

    s_status_value = lv_label_create(panel);
    lv_label_set_text(s_status_value, "ready for bring-up");
    lv_obj_align_to(s_status_value, status_label, LV_ALIGN_OUT_RIGHT_MID, 12, 0);

    lv_obj_t *hint = lv_label_create(panel);
    lv_label_set_text(hint,
                      "Safe round UI area in use.\n"
                      "Next steps: audio, wake word, AWS.");
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -18);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(hint, lv_color_hex(0xB8C2CC), 0);
}

esp_err_t ui_init(void)
{
    if (bsp_board_get_display() == NULL) {
        ESP_LOGE(TAG, "Display not initialized");
        return ESP_FAIL;
    }

    bsp_display_lock(0);
    create_main_screen();
    bsp_display_unlock();

    ESP_LOGI(TAG, "UI initialized");
    return ESP_OK;
}

void ui_set_wifi_status(bool connected)
{
    if (!s_wifi_value || !s_status_value) return;

    bsp_display_lock(0);
    lv_label_set_text(s_wifi_value, connected ? "connected" : "disconnected");
    lv_obj_set_style_text_color(s_wifi_value,
                                connected ? lv_color_hex(0x53D769) : lv_color_hex(0xFF6B6B),
                                0);
    lv_label_set_text(s_status_value, connected ? "network ready" : "waiting for Wi-Fi");
    bsp_display_unlock();
}

void ui_set_mqtt_status(bool connected)
{
    if (!s_mqtt_value || !s_status_value) return;

    bsp_display_lock(0);
    lv_label_set_text(s_mqtt_value, connected ? "connected" : "disconnected");
    lv_obj_set_style_text_color(s_mqtt_value,
                                connected ? lv_color_hex(0x53D769) : lv_color_hex(0xFFB347),
                                0);
    lv_label_set_text(s_status_value, connected ? "cloud link active" : "MQTT not connected");
    bsp_display_unlock();
}
