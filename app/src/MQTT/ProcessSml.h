/**
 * @file ProcessSml.h
 * @author hoffy98
 * @brief 
 * @date 2026-05-12
 */
#pragma once
#include <cstddef>
#include <cstdint>

namespace MQTT
{

int ProcessSmlData(const uint8_t* in, size_t inLen, uint8_t* out, size_t* outLen);

int ProcessSmlToDeviceStatus(const uint8_t* in, size_t inLen, uint8_t* out, size_t* outLen);

}