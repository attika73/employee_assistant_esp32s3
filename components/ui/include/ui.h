#pragma once

#include <stdbool.h>
#include "esp_err.h"

esp_err_t ui_init(void);
void ui_set_wifi_status(bool connected);
void ui_set_mqtt_status(bool connected);
