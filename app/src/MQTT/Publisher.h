/**
 * @file Publisher.h
 * @author hoffy98
 * @brief
 * @date 2026-05-12
 */
#pragma once
#include <Kite/ByteStream.h>

#include <cstddef>
#include <cstdint>

namespace MQTT::Publisher
{

using DataProcessingFn = int (*)(const uint8_t* in, size_t inLen, uint8_t* out, size_t* outLen);

int Init();

int Feed(const char* topic, const Kite::ByteStream& data, DataProcessingFn processDataFn = nullptr);

int Feed(const char* topic, const char* str, DataProcessingFn processDataFn = nullptr);

int Feed(const char* topic, const uint8_t* data, size_t len, DataProcessingFn processDataFn = nullptr);

} // namespace MQTT::Publisher