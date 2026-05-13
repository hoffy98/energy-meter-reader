/**
 * @file Publisher.h
 * @author hoffy98
 * @brief
 * @date 2026-05-12
 */
#pragma once
#include <Kite/ByteStream.h>
#include <Kite/MQTT/Client.h>

#include <cstddef>
#include <cstdint>

namespace MQTT::Publisher
{

using DataProcessingFn = int (*)(const uint8_t* in, size_t inLen, uint8_t* out, size_t* outLen);

int Init();

int Feed(const char* topic, const Kite::ByteStream& data, mqtt_qos qos = MQTT_QOS_0_AT_MOST_ONCE, bool retain = false, DataProcessingFn processDataFn = nullptr);

int Feed(const char* topic, const char* str, mqtt_qos qos = MQTT_QOS_0_AT_MOST_ONCE, bool retain = false, DataProcessingFn processDataFn = nullptr);

int Feed(const char* topic, const uint8_t* data, size_t len, mqtt_qos qos = MQTT_QOS_0_AT_MOST_ONCE, bool retain = false, DataProcessingFn processDataFn = nullptr);

} // namespace MQTT::Publisher