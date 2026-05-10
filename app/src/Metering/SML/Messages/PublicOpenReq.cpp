/**
 * @file PublicOpenReq.cpp
 * @author hoffy98
 * @brief SML_PublicOpen.Req List(7) – serialize / deserialize implementation.
 * @date 2026-05-10
 */
#include "PublicOpenReq.h"

#include <zephyr/logging/log.h>

#include "../Codec.h"

LOG_MODULE_REGISTER(sml_public_open_req, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Serialize
// ---------------------------------------------------------------------------

int PublicOpenReq::Serialize(Kite::ByteStream& bs) const
{
    int rc = Codec::WriteListHeader(bs, 7);
    if (rc < 0)
        return rc;

    // codepage (OPTIONAL)
    if (hasCodepage)
        rc = Codec::WriteOctetString(bs, codepage, codepageLen);
    else
        rc = Codec::WriteAbsent(bs);
    if (rc < 0)
        return rc;

    // clientId (required)
    rc = Codec::WriteOctetString(bs, clientId, clientIdLen);
    if (rc < 0)
        return rc;

    // reqFileId (required)
    rc = Codec::WriteOctetString(bs, reqFileId, reqFileIdLen);
    if (rc < 0)
        return rc;

    // serverId (OPTIONAL)
    if (hasServerId)
        rc = Codec::WriteOctetString(bs, serverId, serverIdLen);
    else
        rc = Codec::WriteAbsent(bs);
    if (rc < 0)
        return rc;

    // username (OPTIONAL)
    if (hasUsername)
        rc = Codec::WriteOctetString(bs, username, usernameLen);
    else
        rc = Codec::WriteAbsent(bs);
    if (rc < 0)
        return rc;

    // password (OPTIONAL)
    if (hasPassword)
        rc = Codec::WriteOctetString(bs, password, passwordLen);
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

int PublicOpenReq::Deserialize(Kite::ByteStream& bs)
{
    size_t count;
    int rc = Codec::ReadListHeader(bs, count);
    if (rc < 0)
    {
        LOG_WRN("PublicOpenReq::Deserialize: ReadListHeader failed (%d)", rc);
        return rc;
    }
    if (count != 7)
    {
        LOG_WRN("PublicOpenReq::Deserialize: expected List(7), got List(%u)",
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
            LOG_WRN("PublicOpenReq: read codepage failed (%d)", rc);
            return rc;
        }
        hasCodepage = true;
    }

    // clientId (required)
    rc = Codec::ReadOctetString(bs, clientId, sizeof(clientId), clientIdLen);
    if (rc < 0)
    {
        LOG_WRN("PublicOpenReq: read clientId failed (%d)", rc);
        return rc;
    }

    // reqFileId (required)
    rc = Codec::ReadOctetString(bs, reqFileId, sizeof(reqFileId), reqFileIdLen);
    if (rc < 0)
    {
        LOG_WRN("PublicOpenReq: read reqFileId failed (%d)", rc);
        return rc;
    }

    // serverId (OPTIONAL)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasServerId = false;
    }
    else
    {
        rc = Codec::ReadOctetString(bs, serverId, sizeof(serverId), serverIdLen);
        if (rc < 0)
        {
            LOG_WRN("PublicOpenReq: read serverId failed (%d)", rc);
            return rc;
        }
        hasServerId = true;
    }

    // username (OPTIONAL)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasUsername = false;
    }
    else
    {
        rc = Codec::ReadOctetString(bs, username, sizeof(username), usernameLen);
        if (rc < 0)
        {
            LOG_WRN("PublicOpenReq: read username failed (%d)", rc);
            return rc;
        }
        hasUsername = true;
    }

    // password (OPTIONAL)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasPassword = false;
    }
    else
    {
        rc = Codec::ReadOctetString(bs, password, sizeof(password), passwordLen);
        if (rc < 0)
        {
            LOG_WRN("PublicOpenReq: read password failed (%d)", rc);
            return rc;
        }
        hasPassword = true;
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
            LOG_WRN("PublicOpenReq: read smlVersion failed (%d)", rc);
            return rc;
        }
        hasSmlVersion = true;
        smlVersion    = static_cast<uint8_t>(v);
    }

    return 0;
}

} // namespace Sml