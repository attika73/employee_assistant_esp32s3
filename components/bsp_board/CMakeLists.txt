idf_component_register(
    SRCS "bsp_board.c" "bsp_display.c" "bsp_touch.c" "bsp_audio.c"
    INCLUDE_DIRS "include"
    REQUIRES lvgl esp_event waveshare__esp32_s3_touch_amoled_1_75
)
