/**
 * @file Status.cpp
 * @author hoffy98
 * @brief SML_Status IMPLICIT CHOICE – serialize / deserialize implementation.
 * @date 2026-05-10
 */
#include "Status.h"

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(sml_status, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Serialize
// ---------------------------------------------------------------------------

int Status::Serialize(Kite::ByteStream& bs) const
{
    if (!present)
    {
        return Codec::WriteAbsent(bs);
    }

    // Encode using the smallest Unsigned type that fits.
    if (value <= UINT8_MAX)
    {
        return Codec::WriteUnsigned8(bs, static_cast<uint8_t>(value));
    }
    if (value <= UINT16_MAX)
    {
        return Codec::WriteUnsigned16(bs, static_cast<uint16_t>(value));
    }
    if (value <= UINT32_MAX)
    {
        return Codec::WriteUnsigned32(bs, static_cast<uint32_t>(value));
    }
    return Codec::WriteUnsigned64(bs, value);
}

// ---------------------------------------------------------------------------
// Deserialize
// ---------------------------------------------------------------------------

int Status::Deserialize(Kite::ByteStream& bs)
{
    bool absent = false;
    int rc      = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
    {
        return rc;
    }
    if (absent)
    {
        present = false;
        value   = 0;
        return 0;
    }

    size_t dLen;
    rc = Codec::ReadUnsigned(bs, value, dLen);
    if (rc < 0)
    {
        LOG_WRN("Status::Deserialize: ReadUnsigned failed (%d)", rc);
        return rc;
    }
    present = true;
    return 0;
}

} // namespace Sml