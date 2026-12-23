/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 07 - Machine Startup Coordination Using Event Groups
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates FreeRTOS event groups, event-bit synchronization,
 *                multi-task initialization, and coordinated machine startup
 *                across both ESP32 processor cores.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>

#define CORE0               0
#define CORE1               1

#define TASK_STACK_SIZE             4096

// Event bits
#define TEMP_READY_BIT              (1 << 0)
#define PRESSURE_READY_BIT          (1 << 1)
#define SAFETY_READY_BIT            (1 << 2)

// Event Group handle
EventGroupHandle_t machineEvents;

// Sensor configuration
typedef struct
{
    EventBits_t bit;
    uint32_t delayMs;
    const char *name;

} SensorConfig;

SensorConfig temperatureConfig =
{
    TEMP_READY_BIT,
    2000,
    "Temperature"
};

SensorConfig pressureConfig =
{
    PRESSURE_READY_BIT,
    4000,
    "Pressure"
};

SensorConfig safetyConfig =
{
    SAFETY_READY_BIT,
    6000,
    "Safety"
};


// =====================================================
// SENSOR TASK
// =====================================================

void vSensorTask(void *parameters)
{
    SensorConfig *config = (SensorConfig *)parameters;

    Serial.printf("%s subsystem initializing...\n", config->name);

    // Simulate subsystem initialization
    vTaskDelay(pdMS_TO_TICKS(config->delayMs));

    Serial.printf("%s subsystem READY!\n", config->name);

    // Notify Event Group
    xEventGroupSetBits(machineEvents, config->bit);

    vTaskDelete(NULL);
}


// =====================================================
// MACHINE CONTROLLER TASK
// =====================================================

void vMachineControllerTask(void *parameters)
{
    Serial.println("\nMachine waiting for all subsystems...");

    EventBits_t receivedEvents;

    // Wait for all three events
    receivedEvents = xEventGroupWaitBits(
        machineEvents,
        TEMP_READY_BIT |
        PRESSURE_READY_BIT |
        SAFETY_READY_BIT,
        pdTRUE,
        pdTRUE,
        portMAX_DELAY
    );

    Serial.println("\n================================");
    Serial.println("ALL SUBSYSTEMS READY!");
    Serial.println("================================");

    if (receivedEvents & TEMP_READY_BIT)
    {
        Serial.println("Temperature: READY");
    }

    if (receivedEvents & PRESSURE_READY_BIT)
    {
        Serial.println("Pressure: READY");
    }

    if (receivedEvents & SAFETY_READY_BIT)
    {
        Serial.println("Safety: READY");
    }

    Serial.println("\nMACHINE STARTED!");

    vTaskDelete(NULL);
}


// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);

    vTaskDelay(pdMS_TO_TICKS(500));

    Serial.println("===== EVENT GROUP EXAMPLE =====");

    machineEvents = xEventGroupCreate();

    if (machineEvents == NULL)
    {
        Serial.println("Event Group creation failed!");
        return;
    }

    // Temperature Task - Core 0
    xTaskCreatePinnedToCore(
        vSensorTask,
        "Temperature Task",
        TASK_STACK_SIZE,
        &temperatureConfig,
        1,
        NULL,
        CORE0
    );

    // Pressure Task - Core 1
    xTaskCreatePinnedToCore(
        vSensorTask,
        "Pressure Task",
        TASK_STACK_SIZE,
        &pressureConfig,
        1,
        NULL,
        CORE1
    );

    // Safety Task - Core 1
    xTaskCreatePinnedToCore(
        vSensorTask,
        "Safety Task",
        TASK_STACK_SIZE,
        &safetyConfig,
        1,
        NULL,
        CORE1
    );

    // Machine Controller - Core 0
    xTaskCreatePinnedToCore(
        vMachineControllerTask,
        "Machine Controller",
        TASK_STACK_SIZE,
        NULL,
        2,
        NULL,
        CORE0
    );
}

void loop()
{}
