#ifndef TASK_MANAGER_H
#define TASK_MANAGER_H

void createTasks();

void vTaskSensorRead(void *pvParameters);
void vTaskLoRaTx(void *pvParameters);
void vTaskLoRaRx(void *pvParameters);
void vTaskWifiHttp(void *pvParameters);

#endif
