/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 05 - Inter-Task Communication Using Task Notifications
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates direct task-to-task communication using FreeRTOS
 *                task notifications, notification values, and dual-core
 *                task execution for temperature monitoring.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>

#define CORE0                 0
#define CORE1                 1

#define TASK_STACK_SIZE       4096

#define SENSOR_TASK_PRIORITY      1
#define PROCESSING_TASK_PRIORITY  2

TaskHandle_t processingTaskHandle = NULL;

// ========================================
// SENSOR TASK
// ========================================

void vSensorTask(void *parameters)
{
    uint32_t temperature;

    while (1)
    {
        // Simulate reading temperature

        temperature = random(20, 41);

        Serial.printf("\nSensor: Temperature = %lu C\n", (unsigned long)temperature);

        // Send temperature to Processing Task
        
        xTaskNotify(processingTaskHandle, temperature, eSetValueWithOverwrite);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

// ========================================
// PROCESSING TASK
// ========================================

void vProcessingTask(void *parameters)
{
    uint32_t receivedTemperature;

    while (1)
    {
        // Wait for notification

        if (xTaskNotifyWait(0, 0xFFFFFFFF, &receivedTemperature, portMAX_DELAY) == pdTRUE)
        {
            Serial.printf("Processing Task: Received temperature = %lu C\n", (unsigned long)receivedTemperature);

            if (receivedTemperature > 35)
            {
                Serial.println("WARNING: High temperature!");
            }
            else
            {
                Serial.println("Temperature is NORMAL.");
            }
        }
    }
}

// ========================================
// SETUP
// ========================================

void setup()
{
    Serial.begin(115200);

    vTaskDelay(pdMS_TO_TICKS(500));

    Serial.println("===== TASK NOTIFICATION EXAMPLE =====");

    // Create Processing Task first

    xTaskCreatePinnedToCore(vProcessingTask, "Processing Task", TASK_STACK_SIZE, NULL, PROCESSING_TASK_PRIORITY, &processingTaskHandle, CORE1);

    // Create Sensor Task

    xTaskCreatePinnedToCore(vSensorTask, "Sensor Task", TASK_STACK_SIZE, NULL, SENSOR_TASK_PRIORITY, NULL, CORE0);
}

void loop()
{}
