/**
 * @file Publisher.cpp
 * @author hoffy98
 * @brief
 * @date 2026-05-12
 */
#include "Publisher.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(mqtt_publisher, CONFIG_MQTT_PUBLISHER_LOG_LEVEL);

#define MQTT_PUBLISHER_QUEUE_SIZE 3
#define MQTT_PUBLISHER_MAX_MESSAGE_DATA_LEN 1024

#define MQTT_PUBLISHER_STACK_SIZE 8192
#define MQTT_PUBLISHER_PRIORITY 5

namespace MQTT::Publisher
{

struct Message
{
    char topic[CONFIG_KITE_MQTT_MAX_TOPIC_LEN];
    bool retain  = false;
    mqtt_qos qos = MQTT_QOS_0_AT_MOST_ONCE;
    uint8_t data[MQTT_PUBLISHER_MAX_MESSAGE_DATA_LEN];
    size_t len;
    DataProcessingFn processDataFn = nullptr;
};

static struct k_msgq s_messageQueue;
static Message s_messageQueueBuffer[MQTT_PUBLISHER_QUEUE_SIZE];

static bool s_initialized = false;

K_THREAD_STACK_DEFINE(s_publisherThreadStack, MQTT_PUBLISHER_STACK_SIZE);
static k_tid_t s_publisherThreadId;
static struct k_thread s_publisherThreadData;

static void PublisherThread(void*, void*, void*)
{
    while (true)
    {
        if (!Kite::MQTT::Client::IsConnected())
        {
            k_sleep(K_SECONDS(1));
            continue;
        }

        Message msg;
        int rc = k_msgq_get(&s_messageQueue, &msg, K_FOREVER);
        if (rc < 0)
        {
            LOG_ERR("Failed to get message from queue: %d", rc);
            continue;
        }

        // Process data if a processing function is provided
        if (msg.processDataFn)
        {
            uint8_t processedData[MQTT_PUBLISHER_MAX_MESSAGE_DATA_LEN];
            size_t processedDataLen = sizeof(processedData);
            int rc = msg.processDataFn(msg.data, msg.len, processedData, &processedDataLen);
            if (rc < 0)
            {
                LOG_ERR("Failed to process data: %d", rc);
                continue;
            }
            // Publish processed data
            Kite::MQTT::Client::Publish(msg.topic, processedData,
                                        processedDataLen, msg.qos, msg.retain);
        }
        else
        {
            // Publish raw data
            Kite::MQTT::Client::Publish(msg.topic, msg.data, msg.len, msg.qos, msg.retain);
        }
    }
}

int Init()
{
    if (s_initialized)
    {
        return 0;
    }

    k_msgq_init(&s_messageQueue, reinterpret_cast<char*>(s_messageQueueBuffer),
                sizeof(Message), MQTT_PUBLISHER_QUEUE_SIZE);

    s_publisherThreadId =
        k_thread_create(&s_publisherThreadData, s_publisherThreadStack,
                        K_THREAD_STACK_SIZEOF(s_publisherThreadStack), PublisherThread,
                        nullptr, nullptr, nullptr, MQTT_PUBLISHER_PRIORITY, 0, K_NO_WAIT);

    s_initialized = true;
    return 0;
}

int Feed(const char* topic, const Kite::ByteStream& data, mqtt_qos qos, bool retain, DataProcessingFn processDataFn)
{
    return Feed(topic, data.GetData(), data.GetWritePos(), qos, retain, processDataFn);
}

int Feed(const char* topic, const char* str, mqtt_qos qos, bool retain, DataProcessingFn processDataFn)
{
    return Feed(topic, reinterpret_cast<const uint8_t*>(str), strlen(str), qos, retain, processDataFn);
}

int Feed(const char* topic, const uint8_t* data, size_t len, mqtt_qos qos, bool retain, DataProcessingFn processDataFn)
{
    if (!s_initialized)
    {
        return -EINVAL;
    }
    if (len > sizeof(Message::data))
    {
        return -EINVAL;
    }

    Message msg = {};

    strncpy(msg.topic, topic, sizeof(msg.topic) - 1);
    msg.topic[sizeof(msg.topic) - 1] = '\0';
    memcpy(msg.data, data, len);
    msg.len           = len;
    msg.processDataFn = processDataFn;
    msg.qos           = qos;
    msg.retain        = retain;

    int rc = k_msgq_put(&s_messageQueue, &msg, K_NO_WAIT);
    if (rc < 0)
    {
        LOG_ERR("Failed to put message in queue: %d", rc);
        return rc;
    }

    return 0;
}

} // namespace MQTT::Publisher