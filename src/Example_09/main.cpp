/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 09 - Interrupt-Driven Emergency Shutdown Using Task Notifications
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates GPIO interrupt handling, ISR-to-task communication,
 *                direct FreeRTOS task notifications, and deferred emergency
 *                processing using ESP32.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>

#define CORE0                       0
#define CORE1                       1

#define TASK_STACK_SIZE             4096

#define EMERGENCY_BUTTON_PIN        4

#define EMERGENCY_TASK_PRIORITY     3

TaskHandle_t emergencyTaskHandle = NULL;

volatile bool machineRunning = true;

// ========================================
// INTERRUPT SERVICE ROUTINE
// ========================================

void IRAM_ATTR vEmergencyISR()
{
    BaseType_t higherPriorityTaskWoken = pdFALSE;

    vTaskNotifyGiveFromISR(emergencyTaskHandle, &higherPriorityTaskWoken);

    if (higherPriorityTaskWoken == pdTRUE)
    {
        portYIELD_FROM_ISR();
    }
}

// ========================================
// EMERGENCY TASK
// ========================================

void vEmergencyTask(void *parameters)
{
    while (1)
    {
        // Wait until ISR notifies this task

        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        // Emergency response happens in task context

        machineRunning = false;

        Serial.println("\n!!! EMERGENCY BUTTON PRESSED !!!");
        Serial.println("Machine STOPPED!");
    }
}

// ========================================
// SETUP
// ========================================

void setup()
{
    Serial.begin(115200);

    pinMode(EMERGENCY_BUTTON_PIN, INPUT_PULLUP);

    Serial.println("Machine starting...");

    machineRunning = true;

    // Create emergency task

    xTaskCreatePinnedToCore(vEmergencyTask, "Emergency Task", TASK_STACK_SIZE, NULL, EMERGENCY_TASK_PRIORITY, &emergencyTaskHandle, CORE1);

    // Attach interrupt after creating the task

    attachInterrupt(digitalPinToInterrupt(EMERGENCY_BUTTON_PIN), vEmergencyISR, FALLING);

    Serial.println("Machine RUNNING!");
    Serial.println("Press the button to stop the machine.");
}

void loop()
{}
