/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 11 - Dual-Core Sensor Monitoring with Queue and Semaphore Synchronization
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates dual-core FreeRTOS task execution, queue-based
 *                communication, mutex-protected shared data, binary semaphore
 *                synchronization, GPIO interrupts, and external LED control.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>

#define CORE0                 0
#define CORE1                 1

#define LED_PIN               2
#define BUTTON_PIN            4

#define TASK_STACK_SIZE       4096
#define QUEUE_SIZE            10

static QueueHandle_t sensorQueue = NULL;
static SemaphoreHandle_t dataMutex = NULL;
static SemaphoreHandle_t buttonSemaphore = NULL;

static int sharedSensorValue = 0;
static bool ledState = false;

void vButtonISR()
{
  BaseType_t higherPriorityTaskWoken = pdFALSE;

  xSemaphoreGiveFromISR(buttonSemaphore, &higherPriorityTaskWoken);

  if (higherPriorityTaskWoken == pdTRUE)
  {
    portYIELD_FROM_ISR();
  }
}

void vSensorTask(void *parameters)
{
  int sensorValue;

  while (1)
  {
    sensorValue = random(0, 101);

    if (xSemaphoreTake(dataMutex, portMAX_DELAY) == pdTRUE)
    {
      sharedSensorValue = sensorValue;
      xSemaphoreGive(dataMutex);
    }

    xQueueSend(sensorQueue, &sensorValue, portMAX_DELAY);

    Serial.print("Sensor Task [Core ");
    Serial.print(xPortGetCoreID());
    Serial.print("]: Sensor value = ");
    Serial.println(sensorValue);

    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void vProcessingTask(void *parameters)
{
  int receivedValue;

  while (1)
  {
    if (xQueueReceive(sensorQueue, &receivedValue, portMAX_DELAY) == pdTRUE)
    {
      Serial.print("Processing Task [Core ");
      Serial.print(xPortGetCoreID());
      Serial.print("]: Received value = ");
      Serial.println(receivedValue);

      if (receivedValue > 50)
      {
        Serial.println("High sensor value detected!");
      }
      else
      {
        Serial.println("Normal sensor value.");
      }
    }
  }
}

void vButtonTask(void *parameters)
{
  while (1)
  {
    if (xSemaphoreTake(buttonSemaphore, portMAX_DELAY) == pdTRUE)
    {
      vTaskDelay(pdMS_TO_TICKS(50));

      if (digitalRead(BUTTON_PIN) == LOW)
      {
        ledState = !ledState;

        digitalWrite(LED_PIN, ledState ? HIGH : LOW);

        Serial.print("Button Task [Core ");
        Serial.print(xPortGetCoreID());
        Serial.print("]: External LED ");
        Serial.println(ledState ? "ON" : "OFF");

        while (digitalRead(BUTTON_PIN) == LOW)
        {
          vTaskDelay(pdMS_TO_TICKS(10));
        }
      }
    }
  }
}

void vMonitorTask(void *parameters)
{
  int currentValue;

  while (1)
  {
    if (xSemaphoreTake(dataMutex, portMAX_DELAY) == pdTRUE)
    {
      currentValue = sharedSensorValue;
      xSemaphoreGive(dataMutex);
    }

    Serial.print("Monitor Task [Core ");
    Serial.print(xPortGetCoreID());
    Serial.print("]: Shared sensor value = ");
    Serial.println(currentValue);

    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

void setup()
{
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(LED_PIN, LOW);

  vTaskDelay(pdMS_TO_TICKS(100));

  Serial.println("========== ESP32 DUAL CORE FREERTOS EXAMPLE ==========");

  sensorQueue = xQueueCreate(QUEUE_SIZE, sizeof(int));
  dataMutex = xSemaphoreCreateMutex();
  buttonSemaphore = xSemaphoreCreateBinary();

  if (sensorQueue == NULL || dataMutex == NULL || buttonSemaphore == NULL)
  {
    Serial.println("Failed to create FreeRTOS objects!");

    vTaskDelete(NULL);
  }

  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), vButtonISR, FALLING);

  xTaskCreatePinnedToCore(vSensorTask, "Sensor Task", TASK_STACK_SIZE, NULL, 2, NULL, CORE0);

  xTaskCreatePinnedToCore(vProcessingTask, "Processing Task", TASK_STACK_SIZE, NULL, 1, NULL, CORE1);

  xTaskCreatePinnedToCore(vButtonTask, "Button Task", TASK_STACK_SIZE, NULL, 2, NULL, CORE1);

  xTaskCreatePinnedToCore(vMonitorTask, "Monitor Task", TASK_STACK_SIZE, NULL, 1, NULL, CORE0);

  Serial.println("All tasks created successfully!");

  vTaskDelete(NULL);
}

void loop()
{}