#include <string.h>
#include "wifi_task.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_log.h"
#include "tcpip_adapter.h"
#include "system_events.h"

static EventGroupHandle_t wifi_event_group;

static uint8_t disconnect_reason = 0;
static tcpip_adapter_ip_info_t ip_info;
static uint32_t retry_num = 0;

static void event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
        xEventGroupSetBits(wifi_event_group, WIFI_START_BIT);

    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        wifi_event_sta_disconnected_t *disconnected = (wifi_event_sta_disconnected_t *)event_data;
        disconnect_reason = disconnected->reason;
        xEventGroupSetBits(wifi_event_group, WIFI_DISCONNECTED_BIT);
    }

    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ip_info = event->ip_info;
        xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

void wifi_task(void *pvParameters)
{
    EventGroupHandle_t sys_eg = (EventGroupHandle_t)pvParameters;

    wifi_event_group = xEventGroupCreate();

    if (wifi_event_group == NULL)
    {
        ESP_LOGE("WiFi", "Failed to create event group");
        esp_restart();
    }

    EventBits_t bits = {0};

    tcpip_adapter_init();

    esp_err_t ret = ESP_FAIL;

    ret = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL);
    if (ret != ESP_OK)
    {
        ESP_LOGE("WiFi", "Register WIFI_EVENT failed: %d", ret);
        esp_restart();
    }

    ret = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL);
    if (ret != ESP_OK)
    {
        ESP_LOGE("WiFi", "Register IP_EVENT failed: %d", ret);
        esp_restart();
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    if ((ret = esp_wifi_init(&cfg)) != ESP_OK)
    {
        ESP_LOGE("WiFi", "esp_wifi_init failed: %d", ret);
        esp_restart();
    }

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
        },
    };

    if (strlen((char *)wifi_config.sta.password))
    {
        wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    }

    ret = esp_wifi_set_mode(WIFI_MODE_STA);
    if (ret != ESP_OK)
    {
        ESP_LOGE("WiFi", "esp_wifi_set_mode failed: 0x%x", ret);
        esp_restart();
    }

    ret = esp_wifi_set_config(ESP_IF_WIFI_STA, &wifi_config);
    if (ret != ESP_OK)
    {
        ESP_LOGE("WiFi", "esp_wifi_set_config failed: 0x%x", ret);
        esp_restart();
    }

    ret = esp_wifi_start();
    if (ret != ESP_OK)
    {
        ESP_LOGE("WiFi", "esp_wifi_start failed: 0x%x", ret);
        esp_restart();
    }

    ESP_LOGI("WiFi", "wifi_setup finished successfully.");

    for (;;)
    {
        bits = xEventGroupWaitBits(wifi_event_group, WIFI_START_BIT | WIFI_CONNECTED_BIT | WIFI_DISCONNECTED_BIT, pdTRUE, pdFALSE, portMAX_DELAY);
        if (bits & WIFI_START_BIT)
        {
            esp_wifi_connect();
            xEventGroupClearBits(sys_eg, SYS_NET_ONLINE_BIT);
        }
        else if (bits & WIFI_DISCONNECTED_BIT)
        {
            ESP_LOGW("WiFi", "Disconnected from SSID:%s, Reason: %d", wifi_config.sta.ssid, disconnect_reason);
            retry_num < MAX_RETRY_NUM ? vTaskDelay(pdMS_TO_TICKS(1000)) : vTaskDelay(pdMS_TO_TICKS(30000));
            retry_num++;
            esp_wifi_connect();
            xEventGroupClearBits(sys_eg, SYS_NET_ONLINE_BIT);
        }
        else if (bits & WIFI_CONNECTED_BIT)
        {
            retry_num = 0;
            xEventGroupSetBits(sys_eg, SYS_NET_ONLINE_BIT);
        }
        else
        {
            ESP_LOGE("WiFi", "Unexpected event");
        }
    }
}