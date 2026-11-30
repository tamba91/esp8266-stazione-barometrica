#ifndef WIFI_TASK_H
#define WIFI_TASK_H

#define WIFI_SSID "TIM-02684173"
#define WIFI_PASSWORD "3P22SZuzYD3FK3bUtfDHtUTF"

#define WIFI_START_BIT BIT0
#define WIFI_CONNECTED_BIT BIT1
#define WIFI_DISCONNECTED_BIT BIT2
#define MAX_RETRY_NUM 5

void wifi_task(void *pvParameters);
#endif // WIFI_TASK_H