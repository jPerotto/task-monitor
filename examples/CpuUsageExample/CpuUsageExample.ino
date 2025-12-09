#include <Arduino.h>
#include <task-monitor.h>

#define DEPTH_STACK_SIZE 4096
#define CRT_TASK_PRIORITY 1

taskMonitor cpuMonitor;
uint8_t idAlarm, idProcess, idEthernet, idModem, idLoRa;

void taskAlarm(void *pvParameters)
{
    for (;;)
    {
        cpuMonitor.loop(idAlarm);
        delay(random(0, 10));
        cpuMonitor.end(idAlarm);
        vTaskDelay(random(0, 100) / portTICK_PERIOD_MS);
    }
}

void taskProcess(void *pvParameters)
{
    for (;;)
    {
        cpuMonitor.loop(idProcess);
        delay(random(0, 30));
        cpuMonitor.end(idProcess);
        vTaskDelay(random(0, 100) / portTICK_PERIOD_MS);
    }
}

void taskEthernet(void *pvParameters)
{
    for (;;)
    {
        cpuMonitor.loop(idEthernet);
        delay(random(0, 100));
        cpuMonitor.end(idEthernet);
        vTaskDelay(random(0, 100) / portTICK_PERIOD_MS);
    }
}

void taskModem(void *pvParameters)
{
    for (;;)
    {
        cpuMonitor.loop(idModem);
        delay(random(0, 300));
        cpuMonitor.end(idModem);
        taskYIELD();
    }
}

void taskLoRa(void *pvParameters)
{
    for (;;)
    {
        cpuMonitor.loop(idLoRa);
        delay(random(0, 1000));
        cpuMonitor.end(idLoRa);
        taskYIELD();
    }
}

void setup(void)
{
    Serial.begin(115200);

    idAlarm = cpuMonitor.add("Alarm");
    idProcess = cpuMonitor.add("Process");
    idEthernet = cpuMonitor.add("Ethernet");
    idModem = cpuMonitor.add("Modem");
    idLoRa = cpuMonitor.add("LoRa");

    xTaskCreatePinnedToCore(taskAlarm, "AlarmTask", DEPTH_STACK_SIZE, NULL, CRT_TASK_PRIORITY, NULL, APP_CPU_NUM);
    xTaskCreatePinnedToCore(taskProcess, "ProcessTask", DEPTH_STACK_SIZE, NULL, CRT_TASK_PRIORITY, NULL, APP_CPU_NUM);
    xTaskCreatePinnedToCore(taskEthernet, "EthernetTask", DEPTH_STACK_SIZE, NULL, CRT_TASK_PRIORITY, NULL, APP_CPU_NUM);
    xTaskCreatePinnedToCore(taskModem, "ModemTask", DEPTH_STACK_SIZE, NULL, CRT_TASK_PRIORITY, NULL, PRO_CPU_NUM);
    xTaskCreatePinnedToCore(taskLoRa, "LoRaTask", DEPTH_STACK_SIZE, NULL, CRT_TASK_PRIORITY, NULL, PRO_CPU_NUM);
}

void loop(void)
{
    delay(random(0, 100));
    cpuMonitor.printCPU();
}
