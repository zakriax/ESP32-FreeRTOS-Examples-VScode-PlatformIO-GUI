/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 03 - Dual-Core Production and Inventory Management
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates dual-core FreeRTOS task execution, mutex-based
 *                shared resource protection, inventory management, concurrent
 *                production, shipping, and periodic monitoring using ESP32.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>
#include <stdint.h>

#define CORE0                   0
#define CORE1                   1

#define TASK_STACK_SIZE         4096

#define MAX_INVENTORY           20

#define PRODUCER_1_ID           1
#define PRODUCER_2_ID           2

// Shared production database
typedef struct
{
    uint32_t totalProduced;
    uint32_t totalShipped;
    uint32_t inventory;
    uint32_t rejectedItems;

} ProductionData;

// Shared resource
static ProductionData productionData = {0, 0, 0, 0};

// Mutex
SemaphoreHandle_t productionMutex;


// =====================================================
// PRODUCTION TASK
// =====================================================

void vProductionTask(void *parameters)
{
    uint32_t taskID = (uint32_t)(uintptr_t)parameters;

    while (1)
    {
        // Simulate manufacturing time
        vTaskDelay(pdMS_TO_TICKS(150 + taskID * 100));

        uint32_t currentInventory;

        if (xSemaphoreTake(productionMutex, portMAX_DELAY) == pdTRUE)
        {
            // Critical section begins

            if (productionData.inventory < MAX_INVENTORY)
            {
                productionData.inventory++;

                productionData.totalProduced++;
            }
            else
            {
                productionData.rejectedItems++;
            }

            currentInventory = productionData.inventory;

            // Critical section ends
            xSemaphoreGive(productionMutex);
        }

        Serial.printf(
            "Producer %lu | Inventory: %lu\n",
            (unsigned long)taskID,
            (unsigned long)currentInventory
        );
    }
}


// =====================================================
// SHIPPING TASK
// =====================================================

void vShippingTask(void *parameters)
{
    while (1)
    {
        // Simulate shipping time
        vTaskDelay(pdMS_TO_TICKS(300));

        uint32_t shipped = 0;
        uint32_t currentInventory;

        if (xSemaphoreTake(productionMutex, portMAX_DELAY) == pdTRUE)
        {
            // Critical section begins

            if (productionData.inventory > 0)
            {
                productionData.inventory--;

                productionData.totalShipped++;

                shipped = 1;
            }

            currentInventory = productionData.inventory;

            // Critical section ends
            xSemaphoreGive(productionMutex);
        }

        if (shipped)
        {
            Serial.printf(
                "Shipping Task | Item Shipped | Remaining: %lu\n",
                (unsigned long)currentInventory
            );
        }
    }
}


// =====================================================
// MONITOR TASK
// =====================================================

void vMonitorTask(void *parameters)
{
    ProductionData snapshot;

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));

        if (xSemaphoreTake(productionMutex, portMAX_DELAY) == pdTRUE)
        {
            // Copy entire shared database
            snapshot = productionData;

            xSemaphoreGive(productionMutex);
        }

        // Print outside critical section

        Serial.println("\n========== PRODUCTION REPORT ==========");

        Serial.printf(
            "Total Produced  : %lu\n",
            (unsigned long)snapshot.totalProduced
        );

        Serial.printf(
            "Total Shipped   : %lu\n",
            (unsigned long)snapshot.totalShipped
        );

        Serial.printf(
            "Current Stock   : %lu\n",
            (unsigned long)snapshot.inventory
        );

        Serial.printf(
            "Rejected Items  : %lu\n",
            (unsigned long)snapshot.rejectedItems
        );

        Serial.println("=======================================\n");
    }
}


// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);

    vTaskDelay(pdMS_TO_TICKS(500));

    Serial.println("\n===== DUAL CORE PRODUCTION SYSTEM =====");

    productionMutex = xSemaphoreCreateMutex();

    if (productionMutex == NULL)
    {
        Serial.println("Mutex creation failed!");

        while (1)
        {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    // Producer 1: Core 0, Priority 2
    xTaskCreatePinnedToCore(
        vProductionTask,
        "Producer 1",
        TASK_STACK_SIZE,
        (void *)(uintptr_t)PRODUCER_1_ID,
        2,
        NULL,
        CORE0
    );

    // Producer 2: Core 1, Priority 2
    xTaskCreatePinnedToCore(
        vProductionTask,
        "Producer 2",
        TASK_STACK_SIZE,
        (void *)(uintptr_t)PRODUCER_2_ID,
        2,
        NULL,
        CORE1
    );

    // Shipping: Core 1, Priority 3
    xTaskCreatePinnedToCore(
        vShippingTask,
        "Shipping Task",
        TASK_STACK_SIZE,
        NULL,
        3,
        NULL,
        CORE1
    );

    // Monitor: Core 0, Priority 1
    xTaskCreatePinnedToCore(
        vMonitorTask,
        "Monitor Task",
        TASK_STACK_SIZE,
        NULL,
        1,
        NULL,
        CORE0
    );
}

void loop()
{}
