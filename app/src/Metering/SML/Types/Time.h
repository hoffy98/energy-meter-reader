/**
 * @file Time.h
 * @author hoffy98
 * @brief SML_Time CHOICE type (List(2) wrapper around a timestamp variant).
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstdint>

#include "../Codec.h"

namespace Sml
{

/**
 * @brief Tag values for the SML_Time CHOICE (tag byte inside List(2)).
 */
enum class TimeTag : uint8_t
{
    SecIndex = 0x01, /**< Unsigned32 device-internal second counter. */
    Timestamp = 0x02, /**< Unsigned32 Unix timestamp (UTC seconds since 1970-01-01). */
    TimestampLocal = 0x03, /**< SML_TimestampLocal: Unix timestamp + local offset + DST offset. */
};

/**
 * @brief Represents the SML_Time CHOICE, encoded on the wire as List(2) = { tag, content }.
 *
 * When @p tag is TimeTag::TimestampLocal all four fields are populated.
 * For TimeTag::SecIndex and TimeTag::Timestamp only @p value is used;
 * @p localOffset and @p seasonOffset are ignored.
 */
struct Time
{
    TimeTag tag    = TimeTag::Timestamp;
    uint32_t value = 0; /**< secIndex or Unix timestamp (UTC). */
    int16_t localOffset = 0; /**< Offset from UTC in minutes (e.g. +60 for CET). TimestampLocal only. */
    int16_t seasonOffset =
        0; /**< DST offset in minutes (e.g. +60 for CEST). TimestampLocal only. */

    /**
     * @brief Serialize into @p bs as a List(2) CHOICE block.
     * @param bs Stream to write into.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& bs) const;

    /**
     * @brief Deserialize from @p bs, consuming the List(2) CHOICE block.
     * @param bs Stream to read from.
     * @return 0 on success, negative errno on failure.
     */
    int Deserialize(Kite::ByteStream& bs);
};

} // namespace Sml
