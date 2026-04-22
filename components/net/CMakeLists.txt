idf_component_register(
    SRCS "wifi.c" "mqtt_client.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_wifi esp_event esp_netif nvs_flash mqtt ui
)
