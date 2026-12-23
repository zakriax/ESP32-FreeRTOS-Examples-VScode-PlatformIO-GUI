/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 02 - Mutex-Based Shared Resource Protection
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates FreeRTOS mutex synchronization, shared resource
 *                protection, concurrent task execution, and race condition
 *                prevention using ESP32.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>

#define CORE0           0
#define CORE1           1

#define TASK_STACK_SIZE             4096

#define ITEMS_PER_TASK              1000

static int productionCount = 0;

SemaphoreHandle_t productionMutex;

void vProductionTask(void *parameters)
{
    for (int i = 0; i < ITEMS_PER_TASK; i++)
    {
        if (xSemaphoreTake(productionMutex, portMAX_DELAY) == pdTRUE)
        {
            productionCount++;

            xSemaphoreGive(productionMutex);
        }
    }

    int taskID = (int)parameters;

    Serial.printf("Production Task %d Completed\n", taskID);

    vTaskDelete(NULL);
}

void vMonitorTask(void *parameters)
{
    int currentCount;

    for (int i = 0; i < 6; i++)
    {
        if (xSemaphoreTake(productionMutex, portMAX_DELAY) == pdTRUE)
        {
            currentCount = productionCount;

            xSemaphoreGive(productionMutex);
        }

        Serial.print("Production Count : ");
        Serial.println(currentCount);

        vTaskDelay(pdMS_TO_TICKS(500));
    }

    vTaskDelete(NULL);
}

void setup()
{
    Serial.begin(115200);

    vTaskDelay(pdMS_TO_TICKS(50));

    Serial.println("====================== FreeRTOS MUTEX EXAMPLE ======================");

    productionMutex = xSemaphoreCreateMutex();

    if (productionMutex == NULL)
    {
        Serial.println("Mutex creation failed!");

        vTaskDelete(NULL);
    }

    xTaskCreatePinnedToCore(vProductionTask, "Production Task 1", TASK_STACK_SIZE, (void *)1, 2, NULL, CORE0);

    xTaskCreatePinnedToCore(vProductionTask, "Production Task 2", TASK_STACK_SIZE, (void *)2, 2, NULL, CORE1);

    xTaskCreatePinnedToCore(vMonitorTask, "Monitor Task", TASK_STACK_SIZE, NULL, 1, NULL, CORE0);
}

void loop()
{}