#include "net.h"
#include "ui.h"

#include "esp_event.h"
#include "esp_log.h"
#include "mqtt_client.h"

#ifndef CONFIG_EMPLOYEE_MQTT_URI
#define CONFIG_EMPLOYEE_MQTT_URI "mqtt://broker.hivemq.com"
#endif

#ifndef CONFIG_EMPLOYEE_MQTT_TOPIC
#define CONFIG_EMPLOYEE_MQTT_TOPIC "employee_assistant/demo/status"
#endif

static const char *TAG = "mqtt";
static esp_mqtt_client_handle_t s_client = NULL;

static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;

    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT connected");
        ui_set_mqtt_status(true);
        esp_mqtt_client_publish(s_client, CONFIG_EMPLOYEE_MQTT_TOPIC,
                                "employee_assistant_esp32s3 online", 0, 1, 0);
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "MQTT disconnected");
        ui_set_mqtt_status(false);
        break;

    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT data: topic=%.*s data=%.*s",
                 event->topic_len, event->topic,
                 event->data_len, event->data);
        break;

    case MQTT_EVENT_ERROR:
        ESP_LOGE(TAG, "MQTT error");
        ui_set_mqtt_status(false);
        break;

    default:
        break;
    }
}

esp_err_t net_mqtt_start(void)
{
    const esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = CONFIG_EMPLOYEE_MQTT_URI,
    };

    s_client = esp_mqtt_client_init(&mqtt_cfg);
    if (!s_client) {
        ESP_LOGE(TAG, "esp_mqtt_client_init failed");
        return ESP_FAIL;
    }

    ESP_ERROR_CHECK(esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL));
    return esp_mqtt_client_start(s_client);
}
