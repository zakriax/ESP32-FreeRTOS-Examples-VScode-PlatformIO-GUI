/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 12 - Industrial Production-Line Controller
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates an integrated industrial control system using
 *                FreeRTOS multitasking, queue sets, software timers, event
 *                groups, task notifications, synchronization, UART
 *                communication, sensor monitoring, fault management, and
 *                system diagnostics.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"
#include "freertos/timers.h"
#include "freertos/stream_buffer.h"
#include "freertos/message_buffer.h"

// -----------------------------------------------------------------------------
// 1. Configuration
// -----------------------------------------------------------------------------

#define SIMULATE_SENSORS                 1

#define OBJECT_SENSOR_PIN                18
#define TEMPERATURE_SENSOR_PIN           34
#define PRESSURE_SENSOR_PIN              35
#define VIBRATION_SENSOR_PIN             32
#define EMERGENCY_BUTTON_PIN             27

#define MOTOR_OUTPUT_PIN                 25
#define COOLING_FAN_PIN                  26
#define BUZZER_PIN                       5
#define MACHINE_LED_PIN                  2
#define WARNING_LED_PIN                  4

#define UART_BAUD_RATE                   115200

#define SENSOR_QUEUE_LENGTH              16
#define COMMAND_QUEUE_LENGTH             8
#define FAULT_QUEUE_LENGTH               8
#define OBJECT_QUEUE_LENGTH              8

#define UART_STREAM_BUFFER_SIZE          256
#define TELEMETRY_MESSAGE_BUFFER_SIZE    512

#define AVAILABLE_WORK_SLOTS             4

#define TEMPERATURE_PERIOD_MS            500
#define PRESSURE_PERIOD_MS               250
#define VIBRATION_PERIOD_MS              100
#define INACTIVITY_TIMEOUT_MS            10000
#define TELEMETRY_PERIOD_MS              2000

#define TEMPERATURE_WARNING              70.0F
#define TEMPERATURE_CRITICAL             85.0F
#define PRESSURE_WARNING                 8.0F
#define PRESSURE_CRITICAL                10.0F
#define VIBRATION_WARNING                 5.0F
#define VIBRATION_CRITICAL                8.0F

#define SAFETY_PRIORITY                  10
#define CONTROLLER_PRIORITY               9
#define MOTOR_PRIORITY                    8
#define SENSOR_PRIORITY                   7
#define OBJECT_PRIORITY                   7
#define COMMUNICATION_PRIORITY            5
#define TELEMETRY_PRIORITY                4
#define DIAGNOSTICS_PRIORITY              3

#define SENSOR_TASK_STACK                 3072
#define CONTROLLER_TASK_STACK             6144
#define COMMUNICATION_TASK_STACK          4096
#define GENERAL_TASK_STACK                3072

// Event-group readiness bits
#define TEMP_READY_BIT                   (1U << 0)
#define PRESSURE_READY_BIT               (1U << 1)
#define VIBRATION_READY_BIT              (1U << 2)
#define COMMUNICATION_READY_BIT           (1U << 3)
#define SAFETY_READY_BIT                 (1U << 4)

#define ALL_READY_BITS                   (TEMP_READY_BIT | \
                                          PRESSURE_READY_BIT | \
                                          VIBRATION_READY_BIT | \
                                          COMMUNICATION_READY_BIT | \
                                          SAFETY_READY_BIT)

// -----------------------------------------------------------------------------
// 2. Data types
// -----------------------------------------------------------------------------

typedef enum
{
    SENSOR_TEMPERATURE,
    SENSOR_PRESSURE,
    SENSOR_VIBRATION
} SensorType;

typedef enum
{
    COMMAND_START,
    COMMAND_STOP,
    COMMAND_RESET,
    COMMAND_STATUS,
    COMMAND_SET_RATE,
    COMMAND_SIM_HOT,
    COMMAND_SIM_OVERPRESSURE,
    COMMAND_SIM_VIBRATION_HIGH,
    COMMAND_SIM_NORMAL
} CommandType;

typedef enum
{
    FAULT_INACTIVITY,
    FAULT_TEMPERATURE_CRITICAL,
    FAULT_PRESSURE_CRITICAL,
    FAULT_VIBRATION_CRITICAL,
    FAULT_EMERGENCY,
    FAULT_SENSOR_STALE
} FaultType;

typedef enum
{
    MACHINE_IDLE,
    MACHINE_STARTING,
    MACHINE_RUNNING,
    MACHINE_WARNING,
    MACHINE_STOPPING,
    MACHINE_FAULT,
    MACHINE_EMERGENCY
} MachineState;

typedef struct
{
    SensorType type;
    float value;
    uint32_t timestamp;
} SensorMessage;

typedef struct
{
    CommandType type;
    int32_t argument;
} OperatorCommand;

typedef struct
{
    FaultType type;
    uint32_t timestamp;
} FaultMessage;

typedef struct
{
    uint32_t objectCount;
    uint32_t timestamp;
} ObjectMessage;

typedef struct
{
    bool motorRunning;
    bool fanRunning;
    uint8_t productionRate;
} MotorCommand;

typedef struct
{
    MachineState state;
    uint32_t productionCount;
    uint32_t rejectedCount;
    float temperature;
    float pressure;
    float vibration;
    uint32_t lastSensorUpdate;
    uint32_t queueOverflows;
} SystemSnapshot;

// -----------------------------------------------------------------------------
// 3. FreeRTOS handles and shared data
// -----------------------------------------------------------------------------

static QueueHandle_t sensorQueue = nullptr;
static QueueHandle_t commandQueue = nullptr;
static QueueHandle_t faultQueue = nullptr;
static QueueHandle_t objectQueue = nullptr;
static QueueHandle_t motorCommandQueue = nullptr;

static QueueSetHandle_t controllerQueueSet = nullptr;

static SemaphoreHandle_t emergencySemaphore = nullptr;
static SemaphoreHandle_t serialMutex = nullptr;
static SemaphoreHandle_t loggingRecursiveMutex = nullptr;
static SemaphoreHandle_t workSlotSemaphore = nullptr;

static EventGroupHandle_t systemEventGroup = nullptr;

static StreamBufferHandle_t uartRxStreamBuffer = nullptr;
static MessageBufferHandle_t telemetryMessageBuffer = nullptr;

static TimerHandle_t temperatureTimer = nullptr;
static TimerHandle_t pressureTimer = nullptr;
static TimerHandle_t vibrationTimer = nullptr;
static TimerHandle_t inactivityTimer = nullptr;

static TaskHandle_t safetyTaskHandle = nullptr;
static TaskHandle_t controllerTaskHandle = nullptr;
static TaskHandle_t motorTaskHandle = nullptr;
static TaskHandle_t temperatureTaskHandle = nullptr;
static TaskHandle_t pressureTaskHandle = nullptr;
static TaskHandle_t vibrationTaskHandle = nullptr;
static TaskHandle_t objectTaskHandle = nullptr;
static TaskHandle_t uartRxTaskHandle = nullptr;
static TaskHandle_t communicationTaskHandle = nullptr;
static TaskHandle_t telemetryTaskHandle = nullptr;
static TaskHandle_t diagnosticsTaskHandle = nullptr;

static std::atomic<bool> emergencyLatched(false);
static std::atomic<uint32_t> queueOverflowCount(0);

static portMUX_TYPE snapshotMux = portMUX_INITIALIZER_UNLOCKED;
static SystemSnapshot systemSnapshot = {};

static uint8_t requestedProductionRate = 50;

// Simulation mode: 0 normal, 1 hot, 2 overpressure, 3 high vibration
static std::atomic<uint8_t> simulationMode(0);

// -----------------------------------------------------------------------------
// 4. Utility functions
// -----------------------------------------------------------------------------

static const char *machineStateName(MachineState state)
{
    switch (state)
    {
        case MACHINE_IDLE:      return "IDLE";
        case MACHINE_STARTING:  return "STARTING";
        case MACHINE_RUNNING:   return "RUNNING";
        case MACHINE_WARNING:   return "WARNING";
        case MACHINE_STOPPING:  return "STOPPING";
        case MACHINE_FAULT:     return "FAULT";
        case MACHINE_EMERGENCY: return "EMERGENCY";
        default:                return "UNKNOWN";
    }
}

static void logLine(const char *message)
{
    if (serialMutex == nullptr)
    {
        return;
    }

    if (xSemaphoreTake(serialMutex, pdMS_TO_TICKS(250)) == pdTRUE)
    {
        Serial.println(message);
        xSemaphoreGive(serialMutex);
    }
}

static void logFault(const char *message)
{
    if (loggingRecursiveMutex == nullptr)
    {
        logLine(message);
        return;
    }

    if (xSemaphoreTakeRecursive(loggingRecursiveMutex, pdMS_TO_TICKS(250)) == pdTRUE)
    {
        // Demonstrates recursive locking: logLine uses serialMutex separately.
        logLine("[FAULT LOG]");
        logLine(message);
        xSemaphoreGiveRecursive(loggingRecursiveMutex);
    }
}

static void publishSnapshot(const SystemSnapshot *snapshot)
{
    portENTER_CRITICAL(&snapshotMux);
    systemSnapshot = *snapshot;
    systemSnapshot.queueOverflows = queueOverflowCount.load();
    portEXIT_CRITICAL(&snapshotMux);
}

static SystemSnapshot readSnapshot()
{
    SystemSnapshot copy;

    portENTER_CRITICAL(&snapshotMux);
    copy = systemSnapshot;
    portEXIT_CRITICAL(&snapshotMux);

    return copy;
}

static bool sendFault(FaultType type)
{
    FaultMessage message;
    message.type = type;
    message.timestamp = millis();

    if (xQueueSend(faultQueue, &message, 0) != pdPASS)
    {
        queueOverflowCount.fetch_add(1);
        return false;
    }

    return true;
}

static bool sendSensorReading(SensorType type, float value)
{
    SensorMessage message;
    message.type = type;
    message.value = value;
    message.timestamp = millis();

    if (xQueueSend(sensorQueue, &message, 0) != pdPASS)
    {
        queueOverflowCount.fetch_add(1);
        return false;
    }

    return true;
}

static void sendMotorCommand(bool running, bool fanRunning)
{
    MotorCommand command;
    command.motorRunning = running;
    command.fanRunning = fanRunning;
    command.productionRate = requestedProductionRate;

    // Keep only the newest motor command if the queue is full.
    if (xQueueSend(motorCommandQueue, &command, 0) != pdPASS)
    {
        xQueueReset(motorCommandQueue);

        if (xQueueSend(motorCommandQueue, &command, 0) != pdPASS)
        {
            queueOverflowCount.fetch_add(1);
        }
    }
}

static void sendTelemetryText(const char *message)
{
    size_t length = strlen(message);

    if (xMessageBufferSend(
            telemetryMessageBuffer,
            message,
            length,
            0) != length)
    {
        queueOverflowCount.fetch_add(1);
    }
}

// -----------------------------------------------------------------------------
// 5. Simulated or real sensor acquisition
// -----------------------------------------------------------------------------

static float readTemperatureSensor()
{
#if SIMULATE_SENSORS
    uint8_t mode = simulationMode.load();

    if (mode == 1)
    {
        return 88.0F;
    }

    float phase = static_cast<float>(millis() % 20000U) / 20000.0F;
    return 45.0F + (5.0F * sinf(phase * 6.2831853F));
#else
    int raw = analogRead(TEMPERATURE_SENSOR_PIN);
    return (static_cast<float>(raw) / 4095.0F) * 100.0F;
#endif
}

static float readPressureSensor()
{
#if SIMULATE_SENSORS
    uint8_t mode = simulationMode.load();

    if (mode == 2)
    {
        return 10.5F;
    }

    float phase = static_cast<float>(millis() % 15000U) / 15000.0F;
    return 6.0F + (0.5F * sinf(phase * 6.2831853F));
#else
    int raw = analogRead(PRESSURE_SENSOR_PIN);
    return (static_cast<float>(raw) / 4095.0F) * 12.0F;
#endif
}

static float readVibrationSensor()
{
#if SIMULATE_SENSORS
    uint8_t mode = simulationMode.load();

    if (mode == 3)
    {
        return 8.5F;
    }

    float phase = static_cast<float>(millis() % 10000U) / 10000.0F;
    return 2.0F + (0.5F * sinf(phase * 6.2831853F));
#else
    int raw = analogRead(VIBRATION_SENSOR_PIN);
    return (static_cast<float>(raw) / 4095.0F) * 10.0F;
#endif
}

// -----------------------------------------------------------------------------
// 6. Software timer callbacks
// Timer callbacks execute in the FreeRTOS Timer Service Task.
// Keep them short and non-blocking.
// -----------------------------------------------------------------------------

static void temperatureTimerCallback(TimerHandle_t timer)
{
    (void)timer;
    xTaskNotifyGive(temperatureTaskHandle);
}

static void pressureTimerCallback(TimerHandle_t timer)
{
    (void)timer;
    xTaskNotifyGive(pressureTaskHandle);
}

static void vibrationTimerCallback(TimerHandle_t timer)
{
    (void)timer;
    xTaskNotifyGive(vibrationTaskHandle);
}

static void inactivityTimerCallback(TimerHandle_t timer)
{
    (void)timer;
    sendFault(FAULT_INACTIVITY);
}

// -----------------------------------------------------------------------------
// 7. Interrupt service routines
// -----------------------------------------------------------------------------

static void IRAM_ATTR emergencyButtonISR()
{
    BaseType_t higherPriorityTaskWoken = pdFALSE;

    xSemaphoreGiveFromISR(emergencySemaphore, &higherPriorityTaskWoken);

    if (higherPriorityTaskWoken == pdTRUE)
    {
        portYIELD_FROM_ISR();
    }
}

static void IRAM_ATTR objectSensorISR()
{
    BaseType_t higherPriorityTaskWoken = pdFALSE;

    vTaskNotifyGiveFromISR(objectTaskHandle, &higherPriorityTaskWoken);

    if (higherPriorityTaskWoken == pdTRUE)
    {
        portYIELD_FROM_ISR();
    }
}

// -----------------------------------------------------------------------------
// 8. Sensor tasks
// -----------------------------------------------------------------------------

static void temperatureTask(void *parameters)
{
    (void)parameters;

    xEventGroupSetBits(systemEventGroup, TEMP_READY_BIT);

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        float value = readTemperatureSensor();
        sendSensorReading(SENSOR_TEMPERATURE, value);
    }
}

static void pressureTask(void *parameters)
{
    (void)parameters;

    xEventGroupSetBits(systemEventGroup, PRESSURE_READY_BIT);

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        float value = readPressureSensor();
        sendSensorReading(SENSOR_PRESSURE, value);
    }
}

static void vibrationTask(void *parameters)
{
    (void)parameters;

    xEventGroupSetBits(systemEventGroup, VIBRATION_READY_BIT);

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        float value = readVibrationSensor();
        sendSensorReading(SENSOR_VIBRATION, value);
    }
}

// -----------------------------------------------------------------------------
// 9. Object detection task
// Uses task notifications and a counting semaphore for work-slot permits.
// -----------------------------------------------------------------------------

static void objectDetectionTask(void *parameters)
{
    (void)parameters;

    while (true)
    {
        uint32_t detectedCount = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (detectedCount == 0)
        {
            continue;
        }

        for (uint32_t i = 0; i < detectedCount; i++)
        {
            if (xSemaphoreTake(workSlotSemaphore, 0) != pdTRUE)
            {
                // No free work slot: record a rejected/overflow event.
                ObjectMessage rejectedMessage;
                rejectedMessage.objectCount = 0;
                rejectedMessage.timestamp = millis();

                if (xQueueSend(objectQueue, &rejectedMessage, 0) != pdPASS)
                {
                    queueOverflowCount.fetch_add(1);
                }

                continue;
            }

            ObjectMessage message;
            message.objectCount = 1;
            message.timestamp = millis();

            if (xQueueSend(objectQueue, &message, 0) != pdPASS)
            {
                xSemaphoreGive(workSlotSemaphore);
                queueOverflowCount.fetch_add(1);
            }
        }
    }
}

// -----------------------------------------------------------------------------
// 10. Safety task
// The independent hardware safety circuit must perform the actual safe stop.
// This task latches the software emergency state and informs the controller.
// -----------------------------------------------------------------------------

static void safetyTask(void *parameters)
{
    (void)parameters;

    xEventGroupSetBits(systemEventGroup, SAFETY_READY_BIT);

    while (true)
    {
        if (xSemaphoreTake(emergencySemaphore, portMAX_DELAY) == pdTRUE)
        {
            emergencyLatched.store(true);

            logFault("EMERGENCY INPUT DETECTED - software shutdown latched");

            sendFault(FAULT_EMERGENCY);
        }
    }
}

// -----------------------------------------------------------------------------
// 11. Motor task
// This task is the normal owner of motor and fan output pins.
// -----------------------------------------------------------------------------

static void motorTask(void *parameters)
{
    (void)parameters;

    MotorCommand command = {};
    bool motorRunning = false;
    bool fanRunning = false;

    while (true)
    {
        if (xQueueReceive(
                motorCommandQueue,
                &command,
                pdMS_TO_TICKS(20)) == pdPASS)
        {
            motorRunning = command.motorRunning;
            fanRunning = command.fanRunning;
        }

        if (emergencyLatched.load())
        {
            motorRunning = false;
            fanRunning = true;
        }

        digitalWrite(MOTOR_OUTPUT_PIN, motorRunning ? HIGH : LOW);
        digitalWrite(COOLING_FAN_PIN, fanRunning ? HIGH : LOW);
        digitalWrite(MACHINE_LED_PIN, motorRunning ? HIGH : LOW);
    }
}

// -----------------------------------------------------------------------------
// 12. Command parser and communication tasks
// UART RX task moves bytes into a stream buffer.
// Communication task parses lines and transmits message-buffer telemetry.
// -----------------------------------------------------------------------------

static void submitCommand(const OperatorCommand *command)
{
    if (xQueueSend(commandQueue, command, pdMS_TO_TICKS(20)) != pdPASS)
    {
        queueOverflowCount.fetch_add(1);
        logLine("Command queue full: command rejected");
    }
}

static void parseCommandLine(char *line)
{
    OperatorCommand command = {};
    command.argument = 0;

    if (strcmp(line, "START") == 0)
    {
        command.type = COMMAND_START;
    }
    else if (strcmp(line, "STOP") == 0)
    {
        command.type = COMMAND_STOP;
    }
    else if (strcmp(line, "RESET") == 0)
    {
        command.type = COMMAND_RESET;
    }
    else if (strcmp(line, "STATUS") == 0)
    {
        command.type = COMMAND_STATUS;
    }
    else if (strcmp(line, "OBJECT") == 0)
    {
        // Simulate an object-sensor interrupt from the command interface.
        xTaskNotifyGive(objectTaskHandle);
        return;
    }
    else if (strcmp(line, "ESTOP") == 0)
    {
        // Software test command; physical button uses the ISR.
        xSemaphoreGive(emergencySemaphore);
        return;
    }
    else if (strcmp(line, "HOT") == 0)
    {
        command.type = COMMAND_SIM_HOT;
    }
    else if (strcmp(line, "OVERPRESSURE") == 0)
    {
        command.type = COMMAND_SIM_OVERPRESSURE;
    }
    else if (strcmp(line, "VIBRATIONHIGH") == 0)
    {
        command.type = COMMAND_SIM_VIBRATION_HIGH;
    }
    else if (strcmp(line, "NORMAL") == 0)
    {
        command.type = COMMAND_SIM_NORMAL;
    }
    else if (strncmp(line, "RATE ", 5) == 0)
    {
        command.type = COMMAND_SET_RATE;
        command.argument = atoi(&line[5]);

        if (command.argument < 1 || command.argument > 100)
        {
            logLine("Rate must be between 1 and 100");
            return;
        }
    }
    else
    {
        logLine("Unknown command");
        return;
    }

    submitCommand(&command);
}

static void uartRxTask(void *parameters)
{
    (void)parameters;

    uint8_t byteValue;

    while (true)
    {
        while (Serial.available() > 0)
        {
            int received = Serial.read();

            if (received >= 0)
            {
                byteValue = static_cast<uint8_t>(received);

                xStreamBufferSend(
                    uartRxStreamBuffer,
                    &byteValue,
                    sizeof(byteValue),
                    0);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

static void communicationTask(void *parameters)
{
    (void)parameters;

    xEventGroupSetBits(systemEventGroup, COMMUNICATION_READY_BIT);

    char commandLine[80] = {};
    size_t commandLength = 0;

    char telemetry[160] = {};

    while (true)
    {
        uint8_t receivedByte;

        size_t received = xStreamBufferReceive(
            uartRxStreamBuffer,
            &receivedByte,
            sizeof(receivedByte),
            pdMS_TO_TICKS(20));

        if (received > 0)
        {
            if (receivedByte == '\r')
            {
                // Ignore carriage return; newline terminates the command.
            }
            else if (receivedByte == '\n')
            {
                commandLine[commandLength] = '\0';

                if (commandLength > 0)
                {
                    parseCommandLine(commandLine);
                }

                commandLength = 0;
            }
            else if (commandLength < sizeof(commandLine) - 1U)
            {
                commandLine[commandLength++] = static_cast<char>(receivedByte);
            }
            else
            {
                commandLength = 0;
                logLine("Command line too long; discarded");
            }
        }

        size_t messageLength = xMessageBufferReceive(
            telemetryMessageBuffer,
            telemetry,
            sizeof(telemetry) - 1U,
            0);

        if (messageLength > 0)
        {
            telemetry[messageLength] = '\0';

            if (xSemaphoreTake(serialMutex, pdMS_TO_TICKS(100)) == pdTRUE)
            {
                Serial.print("[TELEMETRY] ");
                Serial.println(telemetry);
                xSemaphoreGive(serialMutex);
            }
        }
    }
}

// -----------------------------------------------------------------------------
// 13. Telemetry task
// ----------------------------------------------------------------------------- 

static void telemetryTask(void *parameters)
{
    (void)parameters;

    TickType_t lastWakeTime = xTaskGetTickCount();

    while (true)
    {
        vTaskDelayUntil(
            &lastWakeTime,
            pdMS_TO_TICKS(TELEMETRY_PERIOD_MS));

        SystemSnapshot snapshot = readSnapshot();

        char message[160];

        snprintf(
            message,
            sizeof(message),
            "state=%s,production=%lu,rejected=%lu,temp=%.1f,pressure=%.1f,vibration=%.1f,overflows=%lu",
            machineStateName(snapshot.state),
            static_cast<unsigned long>(snapshot.productionCount),
            static_cast<unsigned long>(snapshot.rejectedCount),
            snapshot.temperature,
            snapshot.pressure,
            snapshot.vibration,
            static_cast<unsigned long>(snapshot.queueOverflows));

        sendTelemetryText(message);
    }
}

// -----------------------------------------------------------------------------
// 14. Diagnostics task
// ----------------------------------------------------------------------------- 

static void diagnosticsTask(void *parameters)
{
    (void)parameters;

    while (true)
    {
        UBaseType_t controllerStack = 0;
        UBaseType_t motorStack = 0;

        if (controllerTaskHandle != nullptr)
        {
            controllerStack = uxTaskGetStackHighWaterMark(controllerTaskHandle);
        }

        if (motorTaskHandle != nullptr)
        {
            motorStack = uxTaskGetStackHighWaterMark(motorTaskHandle);
        }

        char message[120];

        snprintf(
            message,
            sizeof(message),
            "Diagnostics: controller stack watermark=%u, motor stack watermark=%u, queue overflows=%lu",
            static_cast<unsigned int>(controllerStack),
            static_cast<unsigned int>(motorStack),
            static_cast<unsigned long>(queueOverflowCount.load()));

        logLine(message);

        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

// -----------------------------------------------------------------------------
// 15. Controller task
// This task owns machine state, evaluates sensor values, and coordinates work.
// It waits on a queue set containing sensor, command, fault, and object queues.
// -----------------------------------------------------------------------------

static void controllerTask(void *parameters)
{
    (void)parameters;

    SystemSnapshot snapshot = {};
    snapshot.state = MACHINE_IDLE;

    bool temperatureValid = false;
    bool pressureValid = false;
    bool vibrationValid = false;

    uint32_t temperatureTimestamp = 0;
    uint32_t pressureTimestamp = 0;
    uint32_t vibrationTimestamp = 0;

    bool warningActive = false;
    bool inactivityWarning = false;
    bool criticalFaultLatched = false;

    uint32_t lastFreshnessCheck = millis();

    EventBits_t readyBits = xEventGroupWaitBits(
        systemEventGroup,
        ALL_READY_BITS,
        pdFALSE,
        pdTRUE,
        pdMS_TO_TICKS(10000));

    if ((readyBits & ALL_READY_BITS) != ALL_READY_BITS)
    {
        snapshot.state = MACHINE_FAULT;
        criticalFaultLatched = true;
        publishSnapshot(&snapshot);
        logFault("Startup failed: required subsystem did not become ready");
        sendMotorCommand(false, false);
    }
    else
    {
        logLine("All required subsystems ready. Controller initialized.");
        publishSnapshot(&snapshot);
    }

    while (true)
    {
        QueueSetMemberHandle_t activeMember =
            xQueueSelectFromSet(controllerQueueSet, pdMS_TO_TICKS(100));

        if (activeMember == sensorQueue)
        {
            SensorMessage message;

            if (xQueueReceive(sensorQueue, &message, 0) == pdPASS)
            {
                switch (message.type)
                {
                    case SENSOR_TEMPERATURE:
                        snapshot.temperature = message.value;
                        temperatureTimestamp = message.timestamp;
                        temperatureValid = true;
                        break;

                    case SENSOR_PRESSURE:
                        snapshot.pressure = message.value;
                        pressureTimestamp = message.timestamp;
                        pressureValid = true;
                        break;

                    case SENSOR_VIBRATION:
                        snapshot.vibration = message.value;
                        vibrationTimestamp = message.timestamp;
                        vibrationValid = true;
                        break;

                    default:
                        break;
                }

                snapshot.lastSensorUpdate = message.timestamp;
            }
        }
        else if (activeMember == commandQueue)
        {
            OperatorCommand command;

            if (xQueueReceive(commandQueue, &command, 0) == pdPASS)
            {
                switch (command.type)
                {
                    case COMMAND_START:
                        if (emergencyLatched.load())
                        {
                            logLine("START rejected: emergency is latched");
                        }
                        else if (criticalFaultLatched)
                        {
                            logLine("START rejected: reset required");
                        }
                        else if (!(temperatureValid && pressureValid && vibrationValid))
                        {
                            logLine("START rejected: waiting for sensor readings");
                        }
                        else
                        {
                            snapshot.state = MACHINE_STARTING;
                            sendMotorCommand(true, false);

                            snapshot.state = MACHINE_RUNNING;
                            xTimerReset(inactivityTimer, 0);

                            logLine("Production started");
                        }
                        break;

                    case COMMAND_STOP:
                        snapshot.state = MACHINE_STOPPING;
                        sendMotorCommand(false, false);
                        xTimerStop(inactivityTimer, 0);
                        snapshot.state = MACHINE_IDLE;
                        logLine("Production stopped");
                        break;

                    case COMMAND_RESET:
                    {
                        bool emergencyButtonReleased =
                            (digitalRead(EMERGENCY_BUTTON_PIN) == HIGH);

                        bool sensorsSafe =
                            temperatureValid &&
                            pressureValid &&
                            vibrationValid &&
                            (snapshot.temperature < TEMPERATURE_CRITICAL) &&
                            (snapshot.pressure < PRESSURE_CRITICAL) &&
                            (snapshot.vibration < VIBRATION_CRITICAL);

                        if (emergencyButtonReleased && sensorsSafe)
                        {
                            // Recovery is explicit: RESET never restarts the motor.
                            emergencyLatched.store(false);
                            criticalFaultLatched = false;
                            warningActive = false;
                            inactivityWarning = false;

                            digitalWrite(BUZZER_PIN, LOW);
                            digitalWrite(WARNING_LED_PIN, LOW);
                            sendMotorCommand(false, false);

                            if (snapshot.state == MACHINE_FAULT ||
                                snapshot.state == MACHINE_EMERGENCY ||
                                snapshot.state == MACHINE_WARNING)
                            {
                                snapshot.state = MACHINE_IDLE;
                            }

                            logLine("Fault reset accepted. Send START to resume.");
                        }
                        else
                        {
                            logLine("RESET rejected: release emergency button and restore safe sensor readings");
                        }
                        break;
                    }

                    case COMMAND_STATUS:
                    {
                        char status[120];

                        snprintf(
                            status,
                            sizeof(status),
                            "Status: state=%s production=%lu rejected=%lu",
                            machineStateName(snapshot.state),
                            static_cast<unsigned long>(snapshot.productionCount),
                            static_cast<unsigned long>(snapshot.rejectedCount));

                        logLine(status);
                        break;
                    }

                    case COMMAND_SET_RATE:
                        requestedProductionRate =
                            static_cast<uint8_t>(command.argument);

                        logLine("Production rate updated");
                        break;

                    case COMMAND_SIM_HOT:
                        simulationMode.store(1);
                        logLine("Simulation: high temperature enabled");
                        break;

                    case COMMAND_SIM_OVERPRESSURE:
                        simulationMode.store(2);
                        logLine("Simulation: high pressure enabled");
                        break;

                    case COMMAND_SIM_VIBRATION_HIGH:
                        simulationMode.store(3);
                        logLine("Simulation: high vibration enabled");
                        break;

                    case COMMAND_SIM_NORMAL:
                        simulationMode.store(0);
                        logLine("Simulation: normal sensor values restored");
                        break;

                    default:
                        break;
                }
            }
        }
        else if (activeMember == faultQueue)
        {
            FaultMessage message;

            if (xQueueReceive(faultQueue, &message, 0) == pdPASS)
            {
                switch (message.type)
                {
                    case FAULT_INACTIVITY:
                        if (snapshot.state == MACHINE_RUNNING ||
                            snapshot.state == MACHINE_WARNING)
                        {
                            inactivityWarning = true;
                            warningActive = true;
                            snapshot.state = MACHINE_WARNING;
                            digitalWrite(BUZZER_PIN, HIGH);
                            digitalWrite(WARNING_LED_PIN, HIGH);
                            logFault("Inactivity warning: no object detected for 10 seconds");
                        }
                        break;

                    case FAULT_TEMPERATURE_CRITICAL:
                    case FAULT_PRESSURE_CRITICAL:
                    case FAULT_VIBRATION_CRITICAL:
                    case FAULT_SENSOR_STALE:
                        criticalFaultLatched = true;
                        snapshot.state = MACHINE_FAULT;
                        sendMotorCommand(false, true);
                        xTimerStop(inactivityTimer, 0);
                        logFault("Critical fault: production stopped");
                        break;

                    case FAULT_EMERGENCY:
                        snapshot.state = MACHINE_EMERGENCY;
                        criticalFaultLatched = true;
                        sendMotorCommand(false, true);
                        xTimerStop(inactivityTimer, 0);
                        logFault("Emergency state latched");
                        break;

                    default:
                        break;
                }
            }
        }
        else if (activeMember == objectQueue)
        {
            ObjectMessage message;

            if (xQueueReceive(objectQueue, &message, 0) == pdPASS)
            {
                if (message.objectCount == 0)
                {
                    snapshot.rejectedCount++;
                }
                else
                {
                    xSemaphoreGive(workSlotSemaphore);

                    if (snapshot.state == MACHINE_RUNNING ||
                        snapshot.state == MACHINE_WARNING)
                    {
                        snapshot.productionCount += message.objectCount;

                        xTimerReset(inactivityTimer, 0);

                        inactivityWarning = false;
                        warningActive = false;
                        digitalWrite(BUZZER_PIN, LOW);
                        digitalWrite(WARNING_LED_PIN, LOW);

                        if (snapshot.state == MACHINE_WARNING)
                        {
                            snapshot.state = MACHINE_RUNNING;
                        }
                    }
                }
            }
        }

        // Evaluate sensor thresholds using the most recent readings.
        bool temperatureCritical =
            temperatureValid &&
            (snapshot.temperature >= TEMPERATURE_CRITICAL);

        bool pressureCritical =
            pressureValid &&
            (snapshot.pressure >= PRESSURE_CRITICAL);

        bool vibrationCritical =
            vibrationValid &&
            (snapshot.vibration >= VIBRATION_CRITICAL);

        if (temperatureCritical)
        {
            sendFault(FAULT_TEMPERATURE_CRITICAL);
            temperatureValid = false; // Prevent repeated enqueue for same sample.
        }

        if (pressureCritical)
        {
            sendFault(FAULT_PRESSURE_CRITICAL);
            pressureValid = false;
        }

        if (vibrationCritical)
        {
            sendFault(FAULT_VIBRATION_CRITICAL);
            vibrationValid = false;
        }

        bool warningCondition =
            inactivityWarning ||
            (temperatureValid && snapshot.temperature > TEMPERATURE_WARNING) ||
            (pressureValid && snapshot.pressure > PRESSURE_WARNING) ||
            (vibrationValid && snapshot.vibration > VIBRATION_WARNING);

        if (warningCondition &&
            (snapshot.state == MACHINE_RUNNING ||
             snapshot.state == MACHINE_WARNING))
        {
            warningActive = true;
            snapshot.state = MACHINE_WARNING;
            digitalWrite(BUZZER_PIN, HIGH);
            digitalWrite(WARNING_LED_PIN, HIGH);
        }
        else if (!warningCondition &&
                 warningActive &&
                 snapshot.state == MACHINE_WARNING)
        {
            warningActive = false;
            digitalWrite(BUZZER_PIN, LOW);
            digitalWrite(WARNING_LED_PIN, LOW);
            snapshot.state = MACHINE_RUNNING;
        }

        // Check whether each sensor has stopped updating.
        uint32_t now = millis();

        if ((now - lastFreshnessCheck) >= 500U)
        {
            lastFreshnessCheck = now;

            if (snapshot.state == MACHINE_RUNNING ||
                snapshot.state == MACHINE_WARNING)
            {
                bool stale =
                    (temperatureValid && (now - temperatureTimestamp > 2000U)) ||
                    (pressureValid && (now - pressureTimestamp > 2000U)) ||
                    (vibrationValid && (now - vibrationTimestamp > 2000U));

                if (stale)
                {
                    sendFault(FAULT_SENSOR_STALE);
                }
            }
        }

        if (emergencyLatched.load())
        {
            snapshot.state = MACHINE_EMERGENCY;
            sendMotorCommand(false, true);
        }

        publishSnapshot(&snapshot);
    }
}

// -----------------------------------------------------------------------------
// 16. Resource creation and validation
// -----------------------------------------------------------------------------

static bool createResources()
{
    sensorQueue = xQueueCreate(SENSOR_QUEUE_LENGTH, sizeof(SensorMessage));
    commandQueue = xQueueCreate(COMMAND_QUEUE_LENGTH, sizeof(OperatorCommand));
    faultQueue = xQueueCreate(FAULT_QUEUE_LENGTH, sizeof(FaultMessage));
    objectQueue = xQueueCreate(OBJECT_QUEUE_LENGTH, sizeof(ObjectMessage));
    motorCommandQueue = xQueueCreate(4, sizeof(MotorCommand));

    if (sensorQueue == nullptr ||
        commandQueue == nullptr ||
        faultQueue == nullptr ||
        objectQueue == nullptr ||
        motorCommandQueue == nullptr)
    {
        return false;
    }

    // Queue set capacity must accommodate the total number of member queue items.
    controllerQueueSet = xQueueCreateSet(
        SENSOR_QUEUE_LENGTH +
        COMMAND_QUEUE_LENGTH +
        FAULT_QUEUE_LENGTH +
        OBJECT_QUEUE_LENGTH);

    if (controllerQueueSet == nullptr)
    {
        return false;
    }

    if (xQueueAddToSet(sensorQueue, controllerQueueSet) != pdPASS ||
        xQueueAddToSet(commandQueue, controllerQueueSet) != pdPASS ||
        xQueueAddToSet(faultQueue, controllerQueueSet) != pdPASS ||
        xQueueAddToSet(objectQueue, controllerQueueSet) != pdPASS)
    {
        return false;
    }

    emergencySemaphore = xSemaphoreCreateBinary();
    serialMutex = xSemaphoreCreateMutex();
    loggingRecursiveMutex = xSemaphoreCreateRecursiveMutex();

    workSlotSemaphore = xSemaphoreCreateCounting(
        AVAILABLE_WORK_SLOTS,
        AVAILABLE_WORK_SLOTS);

    systemEventGroup = xEventGroupCreate();

    uartRxStreamBuffer = xStreamBufferCreate(
        UART_STREAM_BUFFER_SIZE,
        1);

    telemetryMessageBuffer = xMessageBufferCreate(
        TELEMETRY_MESSAGE_BUFFER_SIZE);

    if (emergencySemaphore == nullptr ||
        serialMutex == nullptr ||
        loggingRecursiveMutex == nullptr ||
        workSlotSemaphore == nullptr ||
        systemEventGroup == nullptr ||
        uartRxStreamBuffer == nullptr ||
        telemetryMessageBuffer == nullptr)
    {
        return false;
    }

    return true;
}

static bool createTimers()
{
    temperatureTimer = xTimerCreate(
        "TempTimer",
        pdMS_TO_TICKS(TEMPERATURE_PERIOD_MS),
        pdTRUE,
        nullptr,
        temperatureTimerCallback);

    pressureTimer = xTimerCreate(
        "PressureTimer",
        pdMS_TO_TICKS(PRESSURE_PERIOD_MS),
        pdTRUE,
        nullptr,
        pressureTimerCallback);

    vibrationTimer = xTimerCreate(
        "VibrationTimer",
        pdMS_TO_TICKS(VIBRATION_PERIOD_MS),
        pdTRUE,
        nullptr,
        vibrationTimerCallback);

    inactivityTimer = xTimerCreate(
        "InactivityTimer",
        pdMS_TO_TICKS(INACTIVITY_TIMEOUT_MS),
        pdFALSE,
        nullptr,
        inactivityTimerCallback);

    return temperatureTimer != nullptr &&
           pressureTimer != nullptr &&
           vibrationTimer != nullptr &&
           inactivityTimer != nullptr;
}

static bool createTasks()
{
    BaseType_t result;

    result = xTaskCreatePinnedToCore(
        safetyTask,
        "SafetyTask",
        GENERAL_TASK_STACK,
        nullptr,
        SAFETY_PRIORITY,
        &safetyTaskHandle,
        1);

    if (result != pdPASS) return false;

    result = xTaskCreatePinnedToCore(
        controllerTask,
        "ControllerTask",
        CONTROLLER_TASK_STACK,
        nullptr,
        CONTROLLER_PRIORITY,
        &controllerTaskHandle,
        1);

    if (result != pdPASS) return false;

    result = xTaskCreatePinnedToCore(
        motorTask,
        "MotorTask",
        GENERAL_TASK_STACK,
        nullptr,
        MOTOR_PRIORITY,
        &motorTaskHandle,
        1);

    if (result != pdPASS) return false;

    result = xTaskCreatePinnedToCore(
        temperatureTask,
        "TemperatureTask",
        SENSOR_TASK_STACK,
        nullptr,
        SENSOR_PRIORITY,
        &temperatureTaskHandle,
        1);

    if (result != pdPASS) return false;

    result = xTaskCreatePinnedToCore(
        pressureTask,
        "PressureTask",
        SENSOR_TASK_STACK,
        nullptr,
        SENSOR_PRIORITY,
        &pressureTaskHandle,
        1);

    if (result != pdPASS) return false;

    result = xTaskCreatePinnedToCore(
        vibrationTask,
        "VibrationTask",
        SENSOR_TASK_STACK,
        nullptr,
        SENSOR_PRIORITY,
        &vibrationTaskHandle,
        1);

    if (result != pdPASS) return false;

    result = xTaskCreatePinnedToCore(
        objectDetectionTask,
        "ObjectTask",
        GENERAL_TASK_STACK,
        nullptr,
        OBJECT_PRIORITY,
        &objectTaskHandle,
        1);

    if (result != pdPASS) return false;

    result = xTaskCreatePinnedToCore(
        uartRxTask,
        "UartRxTask",
        GENERAL_TASK_STACK,
        nullptr,
        COMMUNICATION_PRIORITY,
        &uartRxTaskHandle,
        0);

    if (result != pdPASS) return false;

    result = xTaskCreatePinnedToCore(
        communicationTask,
        "CommunicationTask",
        COMMUNICATION_TASK_STACK,
        nullptr,
        COMMUNICATION_PRIORITY,
        &communicationTaskHandle,
        0);

    if (result != pdPASS) return false;

    result = xTaskCreatePinnedToCore(
        telemetryTask,
        "TelemetryTask",
        GENERAL_TASK_STACK,
        nullptr,
        TELEMETRY_PRIORITY,
        &telemetryTaskHandle,
        0);

    if (result != pdPASS) return false;

    result = xTaskCreatePinnedToCore(
        diagnosticsTask,
        "DiagnosticsTask",
        GENERAL_TASK_STACK,
        nullptr,
        DIAGNOSTICS_PRIORITY,
        &diagnosticsTaskHandle,
        0);

    if (result != pdPASS) return false;

    return true;
}

// -----------------------------------------------------------------------------
// 17. Arduino setup and loop
// -----------------------------------------------------------------------------

void setup()
{
    Serial.begin(UART_BAUD_RATE);

    pinMode(OBJECT_SENSOR_PIN, INPUT_PULLUP);
    pinMode(EMERGENCY_BUTTON_PIN, INPUT_PULLUP);

    pinMode(MOTOR_OUTPUT_PIN, OUTPUT);
    pinMode(COOLING_FAN_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(MACHINE_LED_PIN, OUTPUT);
    pinMode(WARNING_LED_PIN, OUTPUT);

    digitalWrite(MOTOR_OUTPUT_PIN, LOW);
    digitalWrite(COOLING_FAN_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(MACHINE_LED_PIN, LOW);
    digitalWrite(WARNING_LED_PIN, LOW);

#if !SIMULATE_SENSORS
    analogReadResolution(12);
    pinMode(TEMPERATURE_SENSOR_PIN, INPUT);
    pinMode(PRESSURE_SENSOR_PIN, INPUT);
    pinMode(VIBRATION_SENSOR_PIN, INPUT);
#endif

    delay(500);

    Serial.println();
    Serial.println("==============================================");
    Serial.println(" ESP32 FreeRTOS Industrial Controller");
    Serial.println(" Sensor simulation enabled by default");
    Serial.println("==============================================");

    if (!createResources())
    {
        Serial.println("FATAL: FreeRTOS resource creation failed");
        while (true)
        {
            digitalWrite(WARNING_LED_PIN, !digitalRead(WARNING_LED_PIN));
            delay(250);
        }
    }

    if (!createTimers())
    {
        Serial.println("FATAL: Software timer creation failed");
        while (true)
        {
            digitalWrite(WARNING_LED_PIN, !digitalRead(WARNING_LED_PIN));
            delay(250);
        }
    }

    if (!createTasks())
    {
        Serial.println("FATAL: Task creation failed");
        emergencyLatched.store(true);

        while (true)
        {
            digitalWrite(MOTOR_OUTPUT_PIN, LOW);
            digitalWrite(WARNING_LED_PIN, !digitalRead(WARNING_LED_PIN));
            delay(250);
        }
    }

    attachInterrupt(
        digitalPinToInterrupt(EMERGENCY_BUTTON_PIN),
        emergencyButtonISR,
        FALLING);

    attachInterrupt(
        digitalPinToInterrupt(OBJECT_SENSOR_PIN),
        objectSensorISR,
        FALLING);

    // Start periodic sensor timers only after their task handles exist.
    xTimerStart(temperatureTimer, 0);
    xTimerStart(pressureTimer, 0);
    xTimerStart(vibrationTimer, 0);

    Serial.println("Initialization submitted. Waiting for subsystem readiness.");
    Serial.println("Commands: START, STOP, RESET, STATUS, OBJECT, ESTOP");
    Serial.println("Simulation: HOT, OVERPRESSURE, VIBRATIONHIGH, NORMAL");
    Serial.println("Production rate: RATE 1..100");
}

void loop()
{}
