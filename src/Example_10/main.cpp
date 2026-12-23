/*
 * =============================================================================
 * Project      : ESP32 FreeRTOS Examples
 * Example      : Example 10 - UART Communication Using FreeRTOS Stream Buffers
 * Author       : Syed Zakria Ibrahim
 * Email        : zakria.ibrahim.official@gmail.com
 * Description  : Demonstrates UART communication, FreeRTOS stream buffers,
 *                producer-consumer architecture, inter-task byte-stream
 *                transfer, and message reconstruction using ESP32.
 * Environment  : Visual Studio Code + PlatformIO
 * Framework    : Arduino
 * Hardware     : ESP32
 * =============================================================================
 */

#include <Arduino.h>

#define CORE0                       0
#define CORE1                       1

#define UART_RECEIVER_PRIORITY      3
#define PROCESSING_PRIORITY         2

#define TASK_STACK_SIZE             4096

#define STREAM_BUFFER_SIZE          128
#define STREAM_TRIGGER_LEVEL        1

#define UART_RX_PIN                 16
#define UART_TX_PIN                 17

#define UART_BAUD_RATE              115200

#define RECEIVE_BUFFER_SIZE         32
#define MESSAGE_BUFFER_SIZE         64

static StreamBufferHandle_t uartStreamBuffer;
static SemaphoreHandle_t serialMutex;

void printMessage(const char *message)
{
    if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE)
    {
        Serial.println(message);
        xSemaphoreGive(serialMutex);
    }
}

void uartTransmitterTask(void *parameters)
{
    while (1)
    {
        Serial2.println("TEMP     :     25");
        Serial2.println("PRESSURE :     101");
        Serial2.println("MOTOR    :     RUNNING");

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void uartReceiverTask(void *parameters)
{
    uint8_t receiveBuffer[RECEIVE_BUFFER_SIZE];

    while (1)
    {
        size_t availableBytes = Serial2.available();

        if (availableBytes > 0)
        {
            size_t bytesToRead = availableBytes;

            if (bytesToRead > sizeof(receiveBuffer))
            {
                bytesToRead = sizeof(receiveBuffer);
            }

            size_t bytesRead = Serial2.readBytes(receiveBuffer, bytesToRead);

            if (bytesRead > 0)
            {
                size_t bytesSent = xStreamBufferSend(uartStreamBuffer, receiveBuffer, bytesRead, pdMS_TO_TICKS(100));

                if (bytesSent < bytesRead)
                {
                    printMessage("Warning: Stream Buffer overflow or timeout!");
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void dataProcessingTask(void *parameters)
{
    uint8_t receiveBuffer[RECEIVE_BUFFER_SIZE];

    char messageBuffer[MESSAGE_BUFFER_SIZE];

    size_t messageIndex = 0;

    while (1)
    {
        size_t bytesReceived = xStreamBufferReceive(uartStreamBuffer, receiveBuffer, sizeof(receiveBuffer), portMAX_DELAY);

        if (bytesReceived > 0)
        {
            for (size_t i = 0; i < bytesReceived; i++)
            {
                char receivedCharacter = static_cast<char>(receiveBuffer[i]);

                if (receivedCharacter == '\n')
                {
                    messageBuffer[messageIndex] = '\0';

                    if (messageIndex > 0 && messageBuffer[messageIndex - 1] == '\r')
                    {
                        messageBuffer[messageIndex - 1] = '\0';
                    }

                    printMessage(messageBuffer);

                    messageIndex = 0;
                }
                else
                {
                    if (messageIndex < (MESSAGE_BUFFER_SIZE - 1))
                    {
                        messageBuffer[messageIndex++] = receivedCharacter;
                    }
                    else
                    {
                        messageIndex = 0;
                        printMessage("Error: Incoming message too long!");
                    }
                }
            }
        }
    }
}

void setup()
{
    Serial.begin(115200);

    Serial2.begin(UART_BAUD_RATE, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);

    serialMutex = xSemaphoreCreateMutex();
    if (serialMutex == NULL)
    {
        Serial.println("Serial mutex creation failed!");
        return;
    }

    uartStreamBuffer = xStreamBufferCreate(STREAM_BUFFER_SIZE, STREAM_TRIGGER_LEVEL);
    if (uartStreamBuffer == NULL)
    {
        printMessage("Stream Buffer creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(uartTransmitterTask, "UART Transmitter", TASK_STACK_SIZE, NULL, 1, NULL, CORE0) != pdPASS)
    {
        printMessage("UART Transmitter task creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(uartReceiverTask, "UART Receiver", TASK_STACK_SIZE, NULL, UART_RECEIVER_PRIORITY, NULL, CORE0) != pdPASS)
    {
        printMessage("UART Receiver task creation failed!");
        return;
    }

    if (xTaskCreatePinnedToCore(dataProcessingTask, "Data Processing", TASK_STACK_SIZE, NULL, PROCESSING_PRIORITY, NULL, CORE1) != pdPASS)
    {
        printMessage("Data Processing task creation failed!");
        return;
    }

    printMessage("UART Stream Buffer system started.");
}

void loop()
{}
