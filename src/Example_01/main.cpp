/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 01 - Industrial Production Line with Emergency Shutdown
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates FreeRTOS multitasking, dual-core task execution,
 *                inter-task communication, synchronization, and emergency
 *                shutdown using ESP32.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>
#include <atomic>

#define CORE0                       0
#define CORE1                       1

#define MACHINE1_PRIORITY           2
#define MACHINE2_PRIORITY           3
#define PROCESSING_PRIORITY         4
#define EMERGENCY_PRIORITY          6

#define TASK_STACK_SIZE             4096

#define BUFFER_CAPACITY             3
#define EMERGENCY_BUTTON_PIN        27

#define MACHINE1_DELAY_MS           500
#define MACHINE2_DELAY_MS           700
#define PROCESSING_DELAY_MS         1500

#define SEMAPHORE_WAIT_MS           100

typedef struct
{
    int machineID;
    int itemID;
} ProductionItem;

typedef struct
{
    int machineID;
    uint32_t productionDelayMs;
    int *itemCounter;
} MachineConfig;

static SemaphoreHandle_t emergencySemaphore;
static SemaphoreHandle_t productionSemaphore;
static SemaphoreHandle_t serialMutex;

static QueueHandle_t productionQueue;

static std::atomic<bool> emergencyShutdown(false);

static int machine1ItemCounter = 0;
static int machine2ItemCounter = 0;

static MachineConfig machine1Config =
{
    1,
    MACHINE1_DELAY_MS,
    &machine1ItemCounter
};

static MachineConfig machine2Config =
{
    2,
    MACHINE2_DELAY_MS,
    &machine2ItemCounter
};

void printMessage(const char *message)
{
    if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println(message);
        xSemaphoreGive(serialMutex);
    }
}

void IRAM_ATTR emergencyButtonISR()
{
    BaseType_t higherPriorityTaskWoken = pdFALSE;

    xSemaphoreGiveFromISR(emergencySemaphore, &higherPriorityTaskWoken);

    if (higherPriorityTaskWoken == pdTRUE)
    {
        portYIELD_FROM_ISR();
    }
}

void machineTask(void *parameters)
{
    MachineConfig *config = (MachineConfig *)parameters;

    char output[80];

    while (1)
    {
        if (emergencyShutdown.load())
        {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        if (xSemaphoreTake(productionSemaphore, pdMS_TO_TICKS(SEMAPHORE_WAIT_MS)) == pdTRUE)
        {
            if (emergencyShutdown.load())
            {
                xSemaphoreGive(productionSemaphore);
                continue;
            }

            ProductionItem item;

            item.machineID = config->machineID;
            item.itemID = ++(*config->itemCounter);

            if (xQueueSend(productionQueue, &item, 0) == pdPASS)
            {
                snprintf(output, sizeof(output), "Machine %d produced item %d", item.machineID, item.itemID);
                printMessage(output);
            }
            else
            {
                xSemaphoreGive(productionSemaphore);

                snprintf(output, sizeof(output), "Machine %d: Queue send failed!", config->machineID);
                printMessage(output);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(config->productionDelayMs));
    }
}

void processingTask(void *parameters)
{
    char output[80];

    while (1)
    {
        ProductionItem receivedItem;

        if (xQueueReceive(productionQueue, &receivedItem, portMAX_DELAY) == pdPASS)
        {
            snprintf(output, sizeof(output), "Processing item %d from Machine %d", receivedItem.itemID, receivedItem.machineID);
            printMessage(output);

            vTaskDelay(pdMS_TO_TICKS(PROCESSING_DELAY_MS));

            printMessage("Item processing completed. Production slot released.");

            xSemaphoreGive(productionSemaphore);
        }
    }
}

void emergencyHandlerTask(void *parameters)
{
    while (1)
    {
        if (xSemaphoreTake(emergencySemaphore, portMAX_DELAY) == pdTRUE)
        {
            emergencyShutdown.store(true);

            printMessage("!!! EMERGENCY BUTTON PRESSED !!!");
            printMessage("MACHINE SHUTDOWN ACTIVATED!");
        }
    }
}

void setup()
{
    Serial.begin(115200);

    pinMode(EMERGENCY_BUTTON_PIN, INPUT_PULLUP);

    emergencySemaphore = xSemaphoreCreateBinary();
    if (emergencySemaphore == NULL)
    {
        Serial.println("Emergency semaphore creation failed!");
        return;
    }

    productionSemaphore = xSemaphoreCreateCounting(BUFFER_CAPACITY, BUFFER_CAPACITY);
    if (productionSemaphore == NULL)
    {
        Serial.println("Production semaphore creation failed!");
        return;
    }

    serialMutex = xSemaphoreCreateMutex();
    if (serialMutex == NULL)
    {
        Serial.println("Serial mutex creation failed!");
        return;
    }

    productionQueue = xQueueCreate(BUFFER_CAPACITY, sizeof(ProductionItem));
    if (productionQueue == NULL)
    {
        printMessage("Production queue creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(machineTask, "Machine 1", TASK_STACK_SIZE, &machine1Config, MACHINE1_PRIORITY, NULL, CORE0) != pdPASS)
    {
        printMessage("Machine 1 task creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(machineTask, "Machine 2", TASK_STACK_SIZE, &machine2Config, MACHINE2_PRIORITY, NULL, CORE0) != pdPASS)
    {
        printMessage("Machine 2 task creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(processingTask, "Processing", TASK_STACK_SIZE, NULL, PROCESSING_PRIORITY, NULL, CORE1) != pdPASS)
    {
        printMessage("Processing task creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(emergencyHandlerTask, "Emergency Handler", TASK_STACK_SIZE, NULL, EMERGENCY_PRIORITY, NULL, CORE1) != pdPASS)
    {
        printMessage("Emergency Handler task creation failed!");
        return;
    }

    attachInterrupt(digitalPinToInterrupt(EMERGENCY_BUTTON_PIN), emergencyButtonISR, FALLING);

    printMessage("Production system started.");
}

void loop()
{}
