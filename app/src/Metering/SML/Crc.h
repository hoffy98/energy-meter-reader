/**
 * @file Crc.h
 * @author hoffy98
 * @brief 
 * @date 2026-05-11
 */
#pragma once

#include <cstddef>
#include <cstdint>

namespace Sml
{

/**
 * @brief CRC16 FSC implementation based on DIN 62056-46
 * 
 * @param data Pointer to the input data buffer.
 * @param length  Length of the input data in bytes.
 * @return uint16_t The computed CRC16 value.
 */
uint16_t Crc(const uint8_t* data, size_t length);

}