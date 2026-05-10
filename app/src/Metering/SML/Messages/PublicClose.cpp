/**
 * @file PublicClose.cpp
 * @author hoffy98
 * @brief SML_PublicClose.Req / .Res List(1) – serialize / deserialize implementation.
 * @date 2026-05-10
 */
#include "PublicClose.h"

#include <zephyr/logging/log.h>

#include "../Codec.h"

LOG_MODULE_REGISTER(sml_public_close, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ===========================================================================
// PublicCloseReq
// ===========================================================================

int PublicCloseReq::Serialize(Kite::ByteStream& bs) const
{
    int rc = Codec::WriteListHeader(bs, 1);
    if (rc < 0)
        return rc;

    if (hasSignature)
        return Codec::WriteOctetString(bs, signature, signatureLen);
    return Codec::WriteAbsent(bs);
}

int PublicCloseReq::Deserialize(Kite::ByteStream& bs)
{
    size_t count;
    int rc = Codec::ReadListHeader(bs, count);
    if (rc < 0)
    {
        LOG_WRN("PublicCloseReq::Deserialize: ReadListHeader failed (%d)", rc);
        return rc;
    }
    if (count != 1)
    {
        LOG_WRN("PublicCloseReq::Deserialize: expected List(1), got List(%u)",
                static_cast<unsigned>(count));
        return -EINVAL;
    }

    bool absent = false;
    rc          = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasSignature = false;
        return 0;
    }
    rc = Codec::ReadOctetString(bs, signature, sizeof(signature), signatureLen);
    if (rc < 0)
    {
        LOG_WRN("PublicCloseReq: read signature failed (%d)", rc);
        return rc;
    }
    hasSignature = true;
    return 0;
}

// ===========================================================================
// PublicCloseRes
// ===========================================================================

int PublicCloseRes::Serialize(Kite::ByteStream& bs) const
{
    int rc = Codec::WriteListHeader(bs, 1);
    if (rc < 0)
        return rc;

    if (hasSignature)
        return Codec::WriteOctetString(bs, signature, signatureLen);
    return Codec::WriteAbsent(bs);
}

int PublicCloseRes::Deserialize(Kite::ByteStream& bs)
{
    size_t count;
    int rc = Codec::ReadListHeader(bs, count);
    if (rc < 0)
    {
        LOG_WRN("PublicCloseRes::Deserialize: ReadListHeader failed (%d)", rc);
        return rc;
    }
    if (count != 1)
    {
        LOG_WRN("PublicCloseRes::Deserialize: expected List(1), got List(%u)",
                static_cast<unsigned>(count));
        return -EINVAL;
    }

    bool absent = false;
    rc          = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasSignature = false;
        return 0;
    }
    rc = Codec::ReadOctetString(bs, signature, sizeof(signature), signatureLen);
    if (rc < 0)
    {
        LOG_WRN("PublicCloseRes: read signature failed (%d)", rc);
        return rc;
    }
    hasSignature = true;
    return 0;
}

} // namespace Sml