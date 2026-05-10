/**
 * @file Value.h
 * @author hoffy98
 * @brief SML_Value IMPLICIT CHOICE type covering all SML primitive value kinds.
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstddef>
#include <cstdint>

#include "../Codec.h"

namespace Sml
{

/**
 * @brief Discriminator tag identifying the active variant inside SmlValue.
 */
enum class ValueType : uint8_t
{
    Absent,      /**< Field is absent (encoded as 0x01). */
    OctetString, /**< Byte string; see SmlValue::strData / SmlValue::strLen. */
    Boolean,     /**< Single boolean byte. */
    Int8,        /**< Signed 8-bit integer. */
    Int16,       /**< Signed 16-bit integer. */
    Int32,       /**< Signed 32-bit integer. */
    Int64,       /**< Signed 64-bit integer. */
    Uint8,       /**< Unsigned 8-bit integer. */
    Uint16,      /**< Unsigned 16-bit integer. */
    Uint32,      /**< Unsigned 32-bit integer. */
    Uint64,      /**< Unsigned 64-bit integer. */
};

/**
 * @brief Represents the SML_Value IMPLICIT CHOICE.
 *
 * The TL byte of the encoded value directly identifies the type; there is no
 * surrounding List wrapper. Numeric values are stored in the anonymous union
 * and selected by @p type. OctetString values are represented as a zero-copy
 * view into the source ByteStream buffer — valid only while that buffer remains
 * unmodified.
 */
struct Value
{
    ValueType type = ValueType::Absent; /**< Active variant. */

    union
    {
        bool boolean;
        int8_t i8;
        int16_t i16;
        int32_t i32;
        int64_t i64;
        uint8_t u8;
        uint16_t u16;
        uint32_t u32;
        uint64_t u64;
    };

    const uint8_t* strData =
        nullptr; /**< Pointer into the source ByteStream. Valid only when type == ValueType::OctetString. */
    size_t strLen = 0; /**< Length of the OctetString data in bytes. */

    /**
     * @brief Serialize into @p bs.
     *
     * Writes the absent marker (0x01) when @p type is ValueType::Absent;
     * otherwise encodes the active union member with the appropriate TL field.
     * @param bs Stream to write into.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& bs) const;

    /**
     * @brief Deserialize from @p bs.
     *
     * Reads the TL byte to determine the type, then populates @p type and
     * either the union member or @p strData / @p strLen accordingly.
     * @param bs Stream to read from.
     * @return 0 on success, negative errno on failure.
     */
    int Deserialize(Kite::ByteStream& bs);
};

} // namespace Sml
