idf_component_register(
    SRCS "ui.c"
    INCLUDE_DIRS "include"
    REQUIRES bsp_board lvgl waveshare__esp32_s3_touch_amoled_1_75
)
