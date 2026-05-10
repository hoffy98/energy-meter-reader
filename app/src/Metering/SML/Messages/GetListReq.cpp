/**
 * @file GetListReq.cpp
 * @author hoffy98
 * @brief SML_GetList.Req List(5) – serialize / deserialize implementation.
 * @date 2026-05-10
 */
#include "GetListReq.h"

#include <zephyr/logging/log.h>

#include "../Codec.h"

LOG_MODULE_REGISTER(sml_get_list_req, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Serialize
// ---------------------------------------------------------------------------

int GetListReq::Serialize(Kite::ByteStream& bs) const
{
    int rc = Codec::WriteListHeader(bs, 5);
    if (rc < 0)
        return rc;

    // clientId (required)
    rc = Codec::WriteOctetString(bs, clientId, clientIdLen);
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

    // listName (OPTIONAL)
    if (hasListName)
        return Codec::WriteOctetString(bs, listName, listNameLen);
    return Codec::WriteAbsent(bs);
}

// ---------------------------------------------------------------------------
// Deserialize
// ---------------------------------------------------------------------------

int GetListReq::Deserialize(Kite::ByteStream& bs)
{
    size_t count;
    int rc = Codec::ReadListHeader(bs, count);
    if (rc < 0)
    {
        LOG_WRN("GetListReq::Deserialize: ReadListHeader failed (%d)", rc);
        return rc;
    }
    if (count != 5)
    {
        LOG_WRN("GetListReq::Deserialize: expected List(5), got List(%u)",
                static_cast<unsigned>(count));
        return -EINVAL;
    }

    bool absent = false;

    // clientId (required)
    rc = Codec::ReadOctetString(bs, clientId, sizeof(clientId), clientIdLen);
    if (rc < 0)
    {
        LOG_WRN("GetListReq: read clientId failed (%d)", rc);
        return rc;
    }

    // serverId (OPTIONAL)
    rc = Codec::ReadAbsent(bs, absent);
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
            LOG_WRN("GetListReq: read serverId failed (%d)", rc);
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
            LOG_WRN("GetListReq: read username failed (%d)", rc);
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
            LOG_WRN("GetListReq: read password failed (%d)", rc);
            return rc;
        }
        hasPassword = true;
    }

    // listName (OPTIONAL)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasListName = false;
    }
    else
    {
        rc = Codec::ReadOctetString(bs, listName, sizeof(listName), listNameLen);
        if (rc < 0)
        {
            LOG_WRN("GetListReq: read listName failed (%d)", rc);
            return rc;
        }
        hasListName = true;
    }

    return 0;
}

} // namespace Sml