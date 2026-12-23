/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 06 - Multi-Source Machine Monitoring Using a Shared Queue
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates FreeRTOS shared queues, multi-task communication,
 *                producer-consumer architecture, emergency message
 *                prioritization, and mutex-based synchronization.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>

#define CORE0                   0
#define CORE1                   1

#define TEMPERATURE_PRIORITY    2
#define PRESSURE_PRIORITY       3
#define CONTROLLER_PRIORITY     4
#define SAFETY_PRIORITY         5

#define TASK_STACK_SIZE         4096

#define QUEUE_LENGTH            5

typedef enum
{
    MSG_TEMPERATURE,
    MSG_PRESSURE,
    MSG_ALERT,
    MSG_EMERGENCY
} MessageType;

typedef enum
{
    SRC_TEMPERATURE,
    SRC_PRESSURE,
    SRC_SAFETY
} MessageSource;

typedef struct
{
    MessageType type;
    MessageSource source;
    int value;
} MachineMessage;

static QueueHandle_t messageQueue;
static SemaphoreHandle_t serialMutex;

void printMessage(const char *message)
{
    if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println(message);

        xSemaphoreGive(serialMutex);
    }
}

void temperatureTask(void *parameters)
{
    while (1)
    {
        MachineMessage message;

        message.source = SRC_TEMPERATURE;

        int temperature = random(25, 100);

        message.value = temperature;

        if (temperature > 80)
        {
            message.type = MSG_ALERT;
        }
        else
        {
            message.type = MSG_TEMPERATURE;
        }

        xQueueSend(messageQueue, &message, portMAX_DELAY);

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void pressureTask(void *parameters)
{
    while (1)
    {
        MachineMessage message;

        message.source = SRC_PRESSURE;

        int pressure = random(100, 200);

        message.value = pressure;

        if (pressure > 150)
        {
            message.type = MSG_ALERT;
        }
        else
        {
            message.type = MSG_PRESSURE;
        }

        xQueueSend(messageQueue, &message, portMAX_DELAY);

        vTaskDelay(pdMS_TO_TICKS(700));
    }
}

void safetyCheckTask(void *parameters)
{
    while (1)
    {
        MachineMessage message;

        int emergency = random(0, 10);

        if (emergency == 0)
        {
            message.source = SRC_SAFETY;

            message.type = MSG_EMERGENCY;

            message.value = emergency;

            if (xQueueSendToFront(messageQueue, &message, 0) != pdPASS)
            {
                printMessage("Emergency message could not be queued!");
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void controllerTask(void *parameters)
{
    char output[80];

    while (1)
    {
        MachineMessage receiveMessage;

        if (xQueueReceive(messageQueue, &receiveMessage, portMAX_DELAY) == pdPASS)
        {
            switch (receiveMessage.type)
            {
                case MSG_TEMPERATURE:

                    snprintf(output, sizeof(output), "Temperature: %d C", receiveMessage.value);

                    printMessage(output);

                    break;

                case MSG_PRESSURE:

                    snprintf(output, sizeof(output), "Pressure: %d PSI", receiveMessage.value);

                    printMessage(output);

                    break;

                case MSG_ALERT:

                    switch (receiveMessage.source)
                    {
                        case SRC_TEMPERATURE:

                            snprintf(output, sizeof(output), "WARNING! High temperature: %d C", receiveMessage.value);

                            printMessage(output);

                            break;

                        case SRC_PRESSURE:

                            snprintf(output, sizeof(output), "WARNING! High pressure: %d PSI", receiveMessage.value);

                            printMessage(output);

                            break;

                        default:

                            printMessage("Unknown alert source!");

                            break;
                    }

                    break;

                case MSG_EMERGENCY:

                    printMessage("!!! --------- EMERGENCY DETECTED --------- !!!");
                    printMessage("MACHINE SHUTDOWN ACTIVATED!");

                    break;

                default:

                    printMessage("Unknown message type!");

                    break;
            }
        }
    }
}

void setup()
{
    Serial.begin(115200);

    serialMutex = xSemaphoreCreateMutex();

    if (serialMutex == NULL)
    {
        Serial.println("Mutex creation failed!");
        return;
    }

    messageQueue = xQueueCreate(QUEUE_LENGTH, sizeof(MachineMessage));

    if (messageQueue == NULL)
    {
        printMessage("Queue creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(temperatureTask, "Temperature", TASK_STACK_SIZE, NULL, TEMPERATURE_PRIORITY, NULL, CORE0) != pdPASS)
    {
        printMessage("Temperature task creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(pressureTask, "Pressure", TASK_STACK_SIZE, NULL, PRESSURE_PRIORITY, NULL, CORE0) != pdPASS)
    {
        printMessage("Pressure task creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(safetyCheckTask, "Safety", TASK_STACK_SIZE, NULL, SAFETY_PRIORITY, NULL, CORE1) != pdPASS)
    {
        printMessage("Safety task creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(controllerTask, "Controller", TASK_STACK_SIZE, NULL, CONTROLLER_PRIORITY, NULL, CORE1) != pdPASS)
    {
        printMessage("Controller task creation failed!");
        return;
    }
}

void loop()
{}