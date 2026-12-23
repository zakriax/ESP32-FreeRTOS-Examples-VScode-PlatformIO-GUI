/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 08 - Industrial Machine Monitoring and Emergency Shutdown
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates an industrial monitoring system using FreeRTOS
 *                tasks, software timers, task notifications, queues, semaphores,
 *                mutexes, atomic state management, sensor monitoring, and
 *                GPIO-based emergency shutdown.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>
#include <atomic>

// ============================================================
// CORE CONFIGURATION
// ============================================================

#define CORE0                       0
#define CORE1                       1

// Task priorities

#define TEMPERATURE_PRIORITY        3
#define PRESSURE_PRIORITY           3
#define VIBRATION_PRIORITY          3
#define CONTROLLER_PRIORITY         4
#define MACHINE_PRIORITY            2
#define EMERGENCY_PRIORITY          5

#define TASK_STACK_SIZE             4096

// Queue configuration

#define CONTROLLER_QUEUE_LENGTH     12

// Timer configuration

#define TEMPERATURE_TIMER_MS        500
#define PRESSURE_TIMER_MS           500
#define VIBRATION_TIMER_MS          500
#define ALARM_TIMER_MS              3000

// Machine configuration

#define MACHINE_PRODUCTION_MS       2000

// GPIO configuration

#define EMERGENCY_BUTTON_PIN        27
#define MACHINE_LED_PIN             2
#define WARNING_LED_PIN             4
#define BUZZER_PIN                  5

// Sensor thresholds

#define TEMPERATURE_WARNING         70.0F
#define TEMPERATURE_CRITICAL        90.0F

#define PRESSURE_WARNING            120.0F
#define PRESSURE_CRITICAL           150.0F

#define VIBRATION_WARNING           5.0F
#define VIBRATION_CRITICAL          10.0F

// Warning bit masks

#define WARNING_TEMPERATURE         (1U << 0)
#define WARNING_PRESSURE            (1U << 1)
#define WARNING_VIBRATION           (1U << 2)

// ============================================================
// ENUMERATIONS
// ============================================================

typedef enum
{
    SENSOR_TEMPERATURE,
    SENSOR_PRESSURE,
    SENSOR_VIBRATION
} SensorType;

typedef enum
{
    MACHINE_IDLE,
    MACHINE_RUNNING,
    MACHINE_WARNING,
    MACHINE_EMERGENCY
} MachineState;

typedef enum
{
    MESSAGE_SENSOR_DATA,
    MESSAGE_ALARM_TIMEOUT
} MessageType;

// ============================================================
// DATA STRUCTURES
// ============================================================

typedef struct
{
    SensorType sensorType;
    float sensorValue;
} SensorMessage;

typedef struct
{
    MessageType messageType;
    SensorMessage sensorData;
} ControllerMessage;

// ============================================================
// GLOBAL VARIABLES
// ============================================================

// Queue

QueueHandle_t controllerQueue;

// Synchronization objects

SemaphoreHandle_t emergencySemaphore;
SemaphoreHandle_t serialMutex;

// Software timers

TimerHandle_t temperatureTimer;
TimerHandle_t pressureTimer;
TimerHandle_t vibrationTimer;
TimerHandle_t alarmTimer;

// Task handles

TaskHandle_t temperatureTaskHandle;
TaskHandle_t pressureTaskHandle;
TaskHandle_t vibrationTaskHandle;
TaskHandle_t controllerTaskHandle;
TaskHandle_t machineTaskHandle;
TaskHandle_t emergencyTaskHandle;

// Shared machine state

std::atomic<bool> emergencyShutdown(false);
std::atomic<MachineState> machineState(MACHINE_IDLE);

// Production counter

uint32_t productionCounter = 0;

// Controller-owned warning state

bool warningDetected = false;
uint32_t activeWarningMask = 0;

// Latest sensor readings
float latestTemperature = 0.0F;
float latestPressure = 0.0F;
float latestVibration = 0.0F;

bool temperatureValid = false;
bool pressureValid = false;
bool vibrationValid = false;

// ============================================================
// SERIAL OUTPUT
// ============================================================

void printMessage(const char *message)
{
    if (serialMutex != NULL)
    {
        if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE)
        {
            Serial.println(message);

            xSemaphoreGive(serialMutex);
        }
    }
}

// ============================================================
// SENSOR SIMULATION
// ============================================================

float readTemperature()
{
    return random(200, 1010) / 10.0F;
}

float readPressure()
{
    return random(800, 1610) / 10.0F;
}

float readVibration()
{
    return random(0, 151) / 10.0F;
}

// ============================================================
// SOFTWARE TIMER CALLBACKS
// ============================================================

void temperatureTimerCallback(TimerHandle_t timer)
{
    if (temperatureTaskHandle != NULL)
    {
        xTaskNotifyGive(temperatureTaskHandle);
    }
}

void pressureTimerCallback(TimerHandle_t timer)
{
    if (pressureTaskHandle != NULL)
    {
        xTaskNotifyGive(pressureTaskHandle);
    }
}

void vibrationTimerCallback(TimerHandle_t timer)
{
    if (vibrationTaskHandle != NULL)
    {
        xTaskNotifyGive(vibrationTaskHandle);
    }
}

void alarmTimerCallback(TimerHandle_t timer)
{
    ControllerMessage message = {};

    message.messageType = MESSAGE_ALARM_TIMEOUT;

    if (controllerQueue != NULL)
    {
        xQueueSend(controllerQueue, &message, 0);
    }
}

// ============================================================
// SENSOR MESSAGE TRANSMISSION
// ============================================================

void sendSensorReading(SensorType sensorType, float sensorValue)
{
    ControllerMessage message = {};

    message.messageType = MESSAGE_SENSOR_DATA;
    message.sensorData.sensorType = sensorType;
    message.sensorData.sensorValue = sensorValue;

    if (xQueueSend(controllerQueue, &message, pdMS_TO_TICKS(100)) != pdPASS)
    {
        printMessage("ERROR: Sensor message queue full!");
    }
}

// ============================================================
// TEMPERATURE TASK
// ============================================================

void temperatureTask(void *parameters)
{
    while (1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (emergencyShutdown.load())
        {
            continue;
        }

        MachineState state = machineState.load();

        if ((state == MACHINE_RUNNING) || (state == MACHINE_WARNING))
        {
            float temperature = readTemperature();

            sendSensorReading(SENSOR_TEMPERATURE, temperature);
        }
    }
}

// ============================================================
// PRESSURE TASK
// ============================================================

void pressureTask(void *parameters)
{
    while (1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (emergencyShutdown.load())
        {
            continue;
        }

        MachineState state = machineState.load();

        if ((state == MACHINE_RUNNING) || (state == MACHINE_WARNING))
        {
            float pressure = readPressure();

            sendSensorReading(SENSOR_PRESSURE, pressure);
        }
    }
}

// ============================================================
// VIBRATION TASK
// ============================================================

void vibrationTask(void *parameters)
{
    while (1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (emergencyShutdown.load())
        {
            continue;
        }

        MachineState state = machineState.load();

        if ((state == MACHINE_RUNNING) || (state == MACHINE_WARNING))
        {
            float vibration = readVibration();

            sendSensorReading(SENSOR_VIBRATION, vibration);
        }
    }
}

// ============================================================
// EMERGENCY SHUTDOWN
// ============================================================

void performEmergencyShutdown()
{
    bool previousState = emergencyShutdown.exchange(true);

    machineState.store(MACHINE_EMERGENCY);

    digitalWrite(MACHINE_LED_PIN, LOW);
    digitalWrite(WARNING_LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);

    if (!previousState)
    {
        printMessage("EMERGENCY: MACHINE SHUTDOWN!");
    }
}

// ============================================================
// WARNING MANAGEMENT
// ============================================================

uint32_t evaluateWarningConditions()
{
    uint32_t warningMask = 0;

    if (temperatureValid && (latestTemperature > TEMPERATURE_WARNING))
    {
        warningMask |= WARNING_TEMPERATURE;
    }

    if (pressureValid && (latestPressure > PRESSURE_WARNING))
    {
        warningMask |= WARNING_PRESSURE;
    }

    if (vibrationValid && (latestVibration > VIBRATION_WARNING))
    {
        warningMask |= WARNING_VIBRATION;
    }

    return warningMask;
}

bool criticalConditionDetected()
{
    if (temperatureValid && (latestTemperature > TEMPERATURE_CRITICAL))
    {
        return true;
    }

    if (pressureValid && (latestPressure > PRESSURE_CRITICAL))
    {
        return true;
    }

    if (vibrationValid && (latestVibration > VIBRATION_CRITICAL))
    {
        return true;
    }

    return false;
}

void activateWarning(uint32_t newWarningMask)
{
    uint32_t newlyDetectedWarnings = newWarningMask & ~activeWarningMask;

    activeWarningMask = newWarningMask;

    if (!warningDetected)
    {
        warningDetected = true;

        machineState.store(MACHINE_WARNING);

        digitalWrite(WARNING_LED_PIN, HIGH);
        digitalWrite(BUZZER_PIN, HIGH);

        printMessage("WARNING: Abnormal sensor condition detected!");

        xTimerStart(alarmTimer, 0);
    }
    else if (newlyDetectedWarnings != 0)
    {
        xTimerReset(alarmTimer, 0);
    }
}

void clearWarning()
{
    if (warningDetected)
    {
        warningDetected = false;
        activeWarningMask = 0;

        digitalWrite(WARNING_LED_PIN, LOW);
        digitalWrite(BUZZER_PIN, LOW);

        xTimerStop(alarmTimer, 0);

        machineState.store(MACHINE_RUNNING);

        printMessage("WARNING CLEARED: Sensor readings normal.");
    }
}

// ============================================================
// CONTROLLER TASK
// ============================================================

void controllerTask(void *parameters)
{
    ControllerMessage message;

    while (1)
    {
        if (xQueueReceive(controllerQueue, &message, portMAX_DELAY) == pdTRUE)
        {
            if (emergencyShutdown.load())
            {
                continue;
            }

            if (message.messageType == MESSAGE_ALARM_TIMEOUT)
            {
                if (warningDetected)
                {
                    printMessage("ALARM TIMEOUT: Checking current sensor conditions.");

                    uint32_t currentWarningMask = evaluateWarningConditions();

                    if (currentWarningMask == 0)
                    {
                        clearWarning();
                    }
                    else
                    {
                        printMessage("WARNING PERSISTS: Machine requires attention.");
                    }
                }

                continue;
            }

            if (message.messageType == MESSAGE_SENSOR_DATA)
            {
                SensorMessage sensorData = message.sensorData;

                switch (sensorData.sensorType)
                {
                    case SENSOR_TEMPERATURE:

                        latestTemperature = sensorData.sensorValue;
                        temperatureValid = true;

                        break;

                    case SENSOR_PRESSURE:

                        latestPressure = sensorData.sensorValue;
                        pressureValid = true;

                        break;

                    case SENSOR_VIBRATION:

                        latestVibration = sensorData.sensorValue;
                        vibrationValid = true;

                        break;

                    default:
                        break;
                }

                if (criticalConditionDetected())
                {
                    performEmergencyShutdown();

                    continue;
                }

                uint32_t currentWarningMask = evaluateWarningConditions();

                if (currentWarningMask != 0)
                {
                    activateWarning(currentWarningMask);
                }
                else
                {
                    clearWarning();
                }
            }
        }
    }
}

// ============================================================
// EMERGENCY BUTTON ISR
// ============================================================

void IRAM_ATTR emergencyButtonISR()
{
    BaseType_t higherPriorityTaskWoken = pdFALSE;

    xSemaphoreGiveFromISR(emergencySemaphore, &higherPriorityTaskWoken);

    if (higherPriorityTaskWoken == pdTRUE)
    {
        portYIELD_FROM_ISR();
    }
}

// ============================================================
// EMERGENCY HANDLER TASK
// ============================================================

void emergencyHandlerTask(void *parameters)
{
    while (1)
    {
        if (xSemaphoreTake(emergencySemaphore, portMAX_DELAY) == pdTRUE)
        {
            performEmergencyShutdown();
        }
    }
}

// ============================================================
// MACHINE OPERATION TASK
// ============================================================

void machineTask(void *parameters)
{
    while (1)
    {
        MachineState state = machineState.load();

        if (state == MACHINE_EMERGENCY)
        {
            printMessage("Machine task stopped permanently.");
            vTaskSuspend(NULL);
        }

        if (state == MACHINE_IDLE)
        {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        productionCounter++;

        char message[64];

        snprintf(message, sizeof(message), "Production Item: %lu", (unsigned long)productionCounter);

        printMessage(message);

        vTaskDelay(pdMS_TO_TICKS(MACHINE_PRODUCTION_MS));
    }
}

// ============================================================
// MACHINE START
// ============================================================

void startMachine()
{
    if (emergencyShutdown.load())
    {
        printMessage("START DENIED: Emergency shutdown is active.");
        return;
    }

    if (machineState.load() == MACHINE_IDLE)
    {
        machineState.store(MACHINE_RUNNING);

        digitalWrite(MACHINE_LED_PIN, HIGH);

        printMessage("MACHINE STARTED");
    }
}

// ============================================================
// RESOURCE CREATION
// ============================================================

bool createSynchronizationObjects()
{
    controllerQueue = xQueueCreate(CONTROLLER_QUEUE_LENGTH, sizeof(ControllerMessage));

    emergencySemaphore = xSemaphoreCreateBinary();

    serialMutex = xSemaphoreCreateMutex();

    if ((controllerQueue == NULL) ||
        (emergencySemaphore == NULL) ||
        (serialMutex == NULL))
    {
        return false;
    }

    return true;
}

bool createSoftwareTimers()
{
    temperatureTimer = xTimerCreate("Temperature Timer", pdMS_TO_TICKS(TEMPERATURE_TIMER_MS), pdTRUE, NULL, temperatureTimerCallback);

    pressureTimer = xTimerCreate("Pressure Timer", pdMS_TO_TICKS(PRESSURE_TIMER_MS), pdTRUE, NULL, pressureTimerCallback);

    vibrationTimer = xTimerCreate("Vibration Timer", pdMS_TO_TICKS(VIBRATION_TIMER_MS), pdTRUE, NULL, vibrationTimerCallback);

    alarmTimer = xTimerCreate("Alarm Timer", pdMS_TO_TICKS(ALARM_TIMER_MS), pdFALSE, NULL, alarmTimerCallback);

    if ((temperatureTimer == NULL) ||
        (pressureTimer == NULL) ||
        (vibrationTimer == NULL) ||
        (alarmTimer == NULL))
    {
        return false;
    }

    return true;
}

// ============================================================
// TASK CREATION
// ============================================================

bool createTasks()
{
    if (xTaskCreatePinnedToCore(temperatureTask, "Temperature Task", TASK_STACK_SIZE, NULL, TEMPERATURE_PRIORITY, &temperatureTaskHandle, CORE0) != pdPASS)
    {
        return false;
    }

    if (xTaskCreatePinnedToCore(pressureTask, "Pressure Task", TASK_STACK_SIZE, NULL, PRESSURE_PRIORITY, &pressureTaskHandle, CORE0) != pdPASS)
    {
        return false;
    }

    if (xTaskCreatePinnedToCore(vibrationTask, "Vibration Task", TASK_STACK_SIZE, NULL, VIBRATION_PRIORITY, &vibrationTaskHandle, CORE1) != pdPASS)
    {
        return false;
    }

    if (xTaskCreatePinnedToCore(controllerTask, "Controller Task", TASK_STACK_SIZE, NULL, CONTROLLER_PRIORITY, &controllerTaskHandle, CORE1) != pdPASS)
    {
        return false;
    }

    if (xTaskCreatePinnedToCore(emergencyHandlerTask, "Emergency Handler", TASK_STACK_SIZE, NULL, EMERGENCY_PRIORITY, &emergencyTaskHandle, CORE1) != pdPASS)
    {
        return false;
    }

    if (xTaskCreatePinnedToCore(machineTask, "Machine Task", TASK_STACK_SIZE, NULL, MACHINE_PRIORITY, &machineTaskHandle, CORE0) != pdPASS)
    {
        return false;
    }

    return true;
}

// ============================================================
// TIMER STARTUP
// ============================================================

bool startSoftwareTimers()
{
    if (xTimerStart(temperatureTimer, pdMS_TO_TICKS(100)) != pdPASS)
    {
        return false;
    }

    if (xTimerStart(pressureTimer, pdMS_TO_TICKS(100)) != pdPASS)
    {
        return false;
    }

    if (xTimerStart(vibrationTimer, pdMS_TO_TICKS(100)) != pdPASS)
    {
        return false;
    }

    return true;
}

// ============================================================
// SETUP
// ============================================================

void setup()
{
    Serial.begin(115200);

    randomSeed(esp_random());

    pinMode(EMERGENCY_BUTTON_PIN, INPUT_PULLUP);

    pinMode(MACHINE_LED_PIN, OUTPUT);
    pinMode(WARNING_LED_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    digitalWrite(MACHINE_LED_PIN, LOW);
    digitalWrite(WARNING_LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);

    if (!createSynchronizationObjects())
    {
        Serial.println("Synchronization object creation failed!");
        return;
    }

    if (!createSoftwareTimers())
    {
        printMessage("Software timer creation failed!");
        return;
    }

    if (!createTasks())
    {
        printMessage("Task creation failed! Machine remains idle.");
        return;
    }

    if (!startSoftwareTimers())
    {
        printMessage("Timer startup failed! Machine remains idle.");
        return;
    }

    attachInterrupt(digitalPinToInterrupt(EMERGENCY_BUTTON_PIN), emergencyButtonISR, FALLING);

    printMessage("Industrial Monitoring System Initialized");

    startMachine();
}

// ============================================================
// LOOP
// ============================================================

void loop()
{}
