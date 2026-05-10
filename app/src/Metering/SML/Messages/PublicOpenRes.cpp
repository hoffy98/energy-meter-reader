/**
 * @file PublicOpenRes.cpp
 * @author hoffy98
 * @brief SML_PublicOpen.Res List(6) – serialize / deserialize implementation.
 * @date 2026-05-10
 */
#include "PublicOpenRes.h"

#include <zephyr/logging/log.h>

#include "../Codec.h"

LOG_MODULE_REGISTER(sml_public_open_res, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Serialize
// ---------------------------------------------------------------------------

int PublicOpenRes::Serialize(Kite::ByteStream& bs) const
{
    int rc = Codec::WriteListHeader(bs, 6);
    if (rc < 0)
        return rc;

    // codepage (OPTIONAL)
    if (hasCodepage)
        rc = Codec::WriteOctetString(bs, codepage, codepageLen);
    else
        rc = Codec::WriteAbsent(bs);
    if (rc < 0)
        return rc;

    // clientId (OPTIONAL)
    if (hasClientId)
        rc = Codec::WriteOctetString(bs, clientId, clientIdLen);
    else
        rc = Codec::WriteAbsent(bs);
    if (rc < 0)
        return rc;

    // reqFileId (required)
    rc = Codec::WriteOctetString(bs, reqFileId, reqFileIdLen);
    if (rc < 0)
        return rc;

    // serverId (required)
    rc = Codec::WriteOctetString(bs, serverId, serverIdLen);
    if (rc < 0)
        return rc;

    // refTime (OPTIONAL)
    if (hasRefTime)
        rc = refTime.Serialize(bs);
    else
        rc = Codec::WriteAbsent(bs);
    if (rc < 0)
        return rc;

    // smlVersion (OPTIONAL)
    if (hasSmlVersion)
        return Codec::WriteUnsigned8(bs, smlVersion);
    return Codec::WriteAbsent(bs);
}

// ---------------------------------------------------------------------------
// Deserialize
// ---------------------------------------------------------------------------

int PublicOpenRes::Deserialize(Kite::ByteStream& bs)
{
    size_t count;
    int rc = Codec::ReadListHeader(bs, count);
    if (rc < 0)
    {
        LOG_WRN("PublicOpenRes::Deserialize: ReadListHeader failed (%d)", rc);
        return rc;
    }
    if (count != 6)
    {
        LOG_WRN("PublicOpenRes::Deserialize: expected List(6), got List(%u)",
                static_cast<unsigned>(count));
        return -EINVAL;
    }

    bool absent = false;
    size_t dLen;

    // codepage (OPTIONAL)
    rc = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasCodepage = false;
    }
    else
    {
        rc = Codec::ReadOctetString(bs, codepage, sizeof(codepage), codepageLen);
        if (rc < 0)
        {
            LOG_WRN("PublicOpenRes: read codepage failed (%d)", rc);
            return rc;
        }
        hasCodepage = true;
    }

    // clientId (OPTIONAL)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasClientId = false;
    }
    else
    {
        rc = Codec::ReadOctetString(bs, clientId, sizeof(clientId), clientIdLen);
        if (rc < 0)
        {
            LOG_WRN("PublicOpenRes: read clientId failed (%d)", rc);
            return rc;
        }
        hasClientId = true;
    }

    // reqFileId (required)
    rc = Codec::ReadOctetString(bs, reqFileId, sizeof(reqFileId), reqFileIdLen);
    if (rc < 0)
    {
        LOG_WRN("PublicOpenRes: read reqFileId failed (%d)", rc);
        return rc;
    }

    // serverId (required)
    rc = Codec::ReadOctetString(bs, serverId, sizeof(serverId), serverIdLen);
    if (rc < 0)
    {
        LOG_WRN("PublicOpenRes: read serverId failed (%d)", rc);
        return rc;
    }

    // refTime (OPTIONAL)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasRefTime = false;
    }
    else
    {
        hasRefTime = true;
        rc         = refTime.Deserialize(bs);
        if (rc < 0)
        {
            LOG_WRN("PublicOpenRes: read refTime failed (%d)", rc);
            return rc;
        }
    }

    // smlVersion (OPTIONAL)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasSmlVersion = false;
    }
    else
    {
        uint64_t v;
        rc = Codec::ReadUnsigned(bs, v, dLen);
        if (rc < 0)
        {
            LOG_WRN("PublicOpenRes: read smlVersion failed (%d)", rc);
            return rc;
        }
        hasSmlVersion = true;
        smlVersion    = static_cast<uint8_t>(v);
    }

    return 0;
}

} // namespace Sml