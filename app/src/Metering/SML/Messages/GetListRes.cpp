/**
 * @file GetListRes.cpp
 * @author hoffy98
 * @brief SML_GetList.Res List(7) – serialize / deserialize implementation.
 * @date 2026-05-10
 */
#include "GetListRes.h"

#include <zephyr/logging/log.h>

#include "../Codec.h"

LOG_MODULE_REGISTER(sml_get_list_res, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Deserialize
// ---------------------------------------------------------------------------

int GetListRes::Deserialize(Kite::ByteStream& bs, EntryCallback onEntry, void* ctx)
{
    size_t count;
    int rc = Codec::ReadListHeader(bs, count);
    if (rc < 0)
    {
        LOG_WRN("GetListRes::Deserialize: ReadListHeader failed (%d)", rc);
        return rc;
    }
    if (count != 7)
    {
        LOG_WRN("GetListRes::Deserialize: expected List(7), got List(%u)",
                static_cast<unsigned>(count));
        return -EINVAL;
    }

    bool absent = false;
    size_t dLen;

    // clientId (OPTIONAL)
    rc = Codec::ReadAbsent(bs, absent);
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
            LOG_WRN("GetListRes: read clientId failed (%d)", rc);
            return rc;
        }
        hasClientId = true;
    }

    // serverId (required)
    rc = Codec::ReadOctetString(bs, serverId, sizeof(serverId), serverIdLen);
    if (rc < 0)
    {
        LOG_WRN("GetListRes: read serverId failed (%d)", rc);
        return rc;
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
            LOG_WRN("GetListRes: read listName failed (%d)", rc);
            return rc;
        }
        hasListName = true;
    }

    // actSensorTime (OPTIONAL)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasActSensorTime = false;
    }
    else
    {
        hasActSensorTime = true;
        rc               = actSensorTime.Deserialize(bs);
        if (rc < 0)
        {
            LOG_WRN("GetListRes: read actSensorTime failed (%d)", rc);
            return rc;
        }
    }

    // valList (SML_List of N ListEntry elements)
    size_t entryCount;
    rc = Codec::ReadListHeader(bs, entryCount);
    if (rc < 0)
    {
        LOG_WRN("GetListRes: read valList header failed (%d)", rc);
        return rc;
    }

    for (size_t i = 0; i < entryCount; ++i)
    {
        ListEntry entry;
        rc = entry.Deserialize(bs);
        if (rc < 0)
        {
            LOG_WRN("GetListRes: deserialize entry %u failed (%d)",
                    static_cast<unsigned>(i), rc);
            return rc;
        }
        rc = onEntry(entry, ctx);
        if (rc != 0)
        {
            return rc;
        }
    }

    // listSignature (OPTIONAL)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasListSignature = false;
    }
    else
    {
        rc = Codec::ReadOctetString(bs, listSignature, sizeof(listSignature), listSignatureLen);
        if (rc < 0)
        {
            LOG_WRN("GetListRes: read listSignature failed (%d)", rc);
            return rc;
        }
        hasListSignature = true;
    }

    // actGatewayTime (OPTIONAL)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
        return rc;
    if (absent)
    {
        hasActGatewayTime = false;
    }
    else
    {
        hasActGatewayTime = true;
        rc                = actGatewayTime.Deserialize(bs);
        if (rc < 0)
        {
            LOG_WRN("GetListRes: read actGatewayTime failed (%d)", rc);
            return rc;
        }
    }

    return 0;
}

// ---------------------------------------------------------------------------
// Serialize
// ---------------------------------------------------------------------------

int GetListRes::Serialize(Kite::ByteStream& bs, EntryProvider nextEntry, void* ctx) const
{
    int rc = Codec::WriteListHeader(bs, 7);
    if (rc < 0)
        return rc;

    // clientId (OPTIONAL)
    if (hasClientId)
        rc = Codec::WriteOctetString(bs, clientId, clientIdLen);
    else
        rc = Codec::WriteAbsent(bs);
    if (rc < 0)
        return rc;

    // serverId (required)
    rc = Codec::WriteOctetString(bs, serverId, serverIdLen);
    if (rc < 0)
        return rc;

    // listName (OPTIONAL)
    if (hasListName)
        rc = Codec::WriteOctetString(bs, listName, listNameLen);
    else
        rc = Codec::WriteAbsent(bs);
    if (rc < 0)
        return rc;

    // actSensorTime (OPTIONAL)
    if (hasActSensorTime)
        rc = actSensorTime.Serialize(bs);
    else
        rc = Codec::WriteAbsent(bs);
    if (rc < 0)
        return rc;

    // valList: write a placeholder list header, serialize entries,
    // then seek back and patch the element count.
    size_t listHeaderPos = bs.GetWritePos();
    rc                   = Codec::WriteListHeader(bs, 0); // placeholder
    if (rc < 0)
        return rc;

    uint8_t entryCount = 0;
    while (true)
    {
        ListEntry entry;
        bool done = false;
        rc        = nextEntry(entry, done, ctx);
        if (rc != 0)
        {
            return rc;
        }
        if (done)
        {
            break;
        }
        rc = entry.Serialize(bs);
        if (rc < 0)
        {
            LOG_WRN("GetListRes::Serialize: entry %u serialize failed (%d)",
                    static_cast<unsigned>(entryCount), rc);
            return rc;
        }
        ++entryCount;
    }

    // Patch the list header with the actual entry count.
    size_t afterListPos = bs.GetWritePos();
    rc                  = bs.SeekWrite(listHeaderPos);
    if (rc < 0)
        return rc;
    rc = Codec::WriteListHeader(bs, entryCount);
    if (rc < 0)
        return rc;
    rc = bs.SeekWrite(afterListPos);
    if (rc < 0)
        return rc;

    // listSignature (OPTIONAL)
    if (hasListSignature)
        rc = Codec::WriteOctetString(bs, listSignature, listSignatureLen);
    else
        rc = Codec::WriteAbsent(bs);
    if (rc < 0)
        return rc;

    // actGatewayTime (OPTIONAL)
    if (hasActGatewayTime)
        return actGatewayTime.Serialize(bs);
    return Codec::WriteAbsent(bs);
}

} // namespace Sml