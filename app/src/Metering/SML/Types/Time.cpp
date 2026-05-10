/**
 * @file Time.cpp
 * @author hoffy98
 * @brief SML_Time CHOICE – serialize / deserialize implementation.
 * @date 2026-05-10
 */
#include "Time.h"

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(sml_time, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Serialize
// ---------------------------------------------------------------------------

int Time::Serialize(Kite::ByteStream& bs) const
{
    // SML_Time is a CHOICE encoded as List(2) = { Unsigned8 tag, content }.
    int rc = Codec::WriteListHeader(bs, 2);
    if (rc < 0)
    {
        return rc;
    }

    rc = Codec::WriteUnsigned8(bs, static_cast<uint8_t>(tag));
    if (rc < 0)
    {
        return rc;
    }

    switch (tag)
    {
    case TimeTag::SecIndex:
    case TimeTag::Timestamp:
        return Codec::WriteUnsigned32(bs, value);

    case TimeTag::TimestampLocal:
        // Content is SML_TimestampLocal = List(3) = { Unsigned32, Integer16, Integer16 }.
        rc = Codec::WriteListHeader(bs, 3);
        if (rc < 0)
        {
            return rc;
        }
        rc = Codec::WriteUnsigned32(bs, value);
        if (rc < 0)
        {
            return rc;
        }
        rc = Codec::WriteInteger16(bs, localOffset);
        if (rc < 0)
        {
            return rc;
        }
        return Codec::WriteInteger16(bs, seasonOffset);

    default:
        LOG_WRN("Time::Serialize: unknown tag %u", static_cast<unsigned>(tag));
        return -EINVAL;
    }
}

// ---------------------------------------------------------------------------
// Deserialize
// ---------------------------------------------------------------------------

int Time::Deserialize(Kite::ByteStream& bs)
{
    // Consume the List(2) header.
    size_t count;
    int rc = Codec::ReadListHeader(bs, count);
    if (rc < 0)
    {
        LOG_WRN("Time::Deserialize: ReadListHeader failed (%d)", rc);
        return rc;
    }
    if (count != 2)
    {
        LOG_WRN("Time::Deserialize: expected List(2), got List(%u)",
                static_cast<unsigned>(count));
        return -EINVAL;
    }

    // Read the tag (Unsigned8).
    uint64_t tagVal;
    size_t dLen;
    rc = Codec::ReadUnsigned(bs, tagVal, dLen);
    if (rc < 0)
    {
        LOG_WRN("Time::Deserialize: read tag failed (%d)", rc);
        return rc;
    }
    tag = static_cast<TimeTag>(static_cast<uint8_t>(tagVal));

    switch (tag)
    {
    case TimeTag::SecIndex:
    case TimeTag::Timestamp:
    {
        uint64_t v;
        rc = Codec::ReadUnsigned(bs, v, dLen);
        if (rc < 0)
        {
            LOG_WRN("Time::Deserialize: read value failed (%d)", rc);
            return rc;
        }
        value = static_cast<uint32_t>(v);
        return 0;
    }

    case TimeTag::TimestampLocal:
    {
        // Content is List(3) = { Unsigned32, Integer16, Integer16 }.
        size_t innerCount;
        rc = Codec::ReadListHeader(bs, innerCount);
        if (rc < 0)
        {
            LOG_WRN("Time::Deserialize: read TimestampLocal list failed (%d)", rc);
            return rc;
        }
        if (innerCount != 3)
        {
            LOG_WRN("Time::Deserialize: expected inner List(3), got List(%u)",
                    static_cast<unsigned>(innerCount));
            return -EINVAL;
        }
        uint64_t v;
        rc = Codec::ReadUnsigned(bs, v, dLen);
        if (rc < 0)
        {
            return rc;
        }
        value = static_cast<uint32_t>(v);

        int64_t lo;
        rc = Codec::ReadInteger(bs, lo, dLen);
        if (rc < 0)
        {
            return rc;
        }
        localOffset = static_cast<int16_t>(lo);

        int64_t so;
        rc = Codec::ReadInteger(bs, so, dLen);
        if (rc < 0)
        {
            return rc;
        }
        seasonOffset = static_cast<int16_t>(so);
        return 0;
    }

    default:
        LOG_WRN("Time::Deserialize: unknown tag %u", static_cast<unsigned>(tag));
        return -EINVAL;
    }
}

} // namespace Sml