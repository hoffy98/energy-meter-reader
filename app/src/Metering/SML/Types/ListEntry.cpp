/**
 * @file ListEntry.cpp
 * @author hoffy98
 * @brief SML_ListEntry List(7) – serialize / deserialize implementation.
 * @date 2026-05-10
 */
#include "ListEntry.h"

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(sml_list_entry, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Serialize
// ---------------------------------------------------------------------------

int ListEntry::Serialize(Kite::ByteStream& bs) const
{
    int rc = Codec::WriteListHeader(bs, 7);
    if (rc < 0)
    {
        return rc;
    }

    // objName (OBIS code)
    rc = Codec::WriteOctetString(bs, objName, objNameLen);
    if (rc < 0)
    {
        return rc;
    }

    // status (OPTIONAL IMPLICIT CHOICE – Status::Serialize handles absent)
    rc = status.Serialize(bs);
    if (rc < 0)
    {
        return rc;
    }

    // valTime (OPTIONAL)
    if (hasValTime)
    {
        rc = valTime.Serialize(bs);
    }
    else
    {
        rc = Codec::WriteAbsent(bs);
    }
    if (rc < 0)
    {
        return rc;
    }

    // unit (OPTIONAL)
    if (hasUnit)
    {
        rc = Codec::WriteUnsigned8(bs, unit);
    }
    else
    {
        rc = Codec::WriteAbsent(bs);
    }
    if (rc < 0)
    {
        return rc;
    }

    // scaler (OPTIONAL)
    if (hasScaler)
    {
        rc = Codec::WriteInteger8(bs, scaler);
    }
    else
    {
        rc = Codec::WriteAbsent(bs);
    }
    if (rc < 0)
    {
        return rc;
    }

    // value (IMPLICIT CHOICE – Value::Serialize handles absent)
    rc = value.Serialize(bs);
    if (rc < 0)
    {
        return rc;
    }

    // valueSignature (OPTIONAL)
    if (hasValueSignature)
    {
        return Codec::WriteOctetString(bs, valueSignature, valueSignatureLen);
    }
    return Codec::WriteAbsent(bs);
}

// ---------------------------------------------------------------------------
// Deserialize
// ---------------------------------------------------------------------------

int ListEntry::Deserialize(Kite::ByteStream& bs)
{
    size_t count;
    int rc = Codec::ReadListHeader(bs, count);
    if (rc < 0)
    {
        LOG_WRN("ListEntry::Deserialize: ReadListHeader failed (%d)", rc);
        return rc;
    }
    if (count != 7)
    {
        LOG_WRN("ListEntry::Deserialize: expected List(7), got List(%u)",
                static_cast<unsigned>(count));
        return -EINVAL;
    }

    // objName (OBIS code)
    rc = Codec::ReadOctetString(bs, objName, sizeof(objName), objNameLen);
    if (rc < 0)
    {
        LOG_WRN("ListEntry::Deserialize: read objName failed (%d)", rc);
        return rc;
    }

    // status (OPTIONAL IMPLICIT CHOICE – Status::Deserialize handles absent)
    rc = status.Deserialize(bs);
    if (rc < 0)
    {
        LOG_WRN("ListEntry::Deserialize: read status failed (%d)", rc);
        return rc;
    }

    // valTime (OPTIONAL) – check for absent marker before delegating
    bool absent = false;
    rc          = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
    {
        return rc;
    }
    if (absent)
    {
        hasValTime = false;
    }
    else
    {
        hasValTime = true;
        rc         = valTime.Deserialize(bs);
        if (rc < 0)
        {
            LOG_WRN("ListEntry::Deserialize: read valTime failed (%d)", rc);
            return rc;
        }
    }

    // unit (OPTIONAL Unsigned8)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
    {
        return rc;
    }
    if (absent)
    {
        hasUnit = false;
        unit    = 0;
    }
    else
    {
        uint64_t v;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, v, dLen);
        if (rc < 0)
        {
            LOG_WRN("ListEntry::Deserialize: read unit failed (%d)", rc);
            return rc;
        }
        hasUnit = true;
        unit    = static_cast<uint8_t>(v);
    }

    // scaler (OPTIONAL Integer8)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
    {
        return rc;
    }
    if (absent)
    {
        hasScaler = false;
        scaler    = 0;
    }
    else
    {
        int64_t v;
        size_t dLen;
        rc = Codec::ReadInteger(bs, v, dLen);
        if (rc < 0)
        {
            LOG_WRN("ListEntry::Deserialize: read scaler failed (%d)", rc);
            return rc;
        }
        hasScaler = true;
        scaler    = static_cast<int8_t>(v);
    }

    // value (IMPLICIT CHOICE – Value::Deserialize handles absent)
    rc = value.Deserialize(bs);
    if (rc < 0)
    {
        LOG_WRN("ListEntry::Deserialize: read value failed (%d)", rc);
        return rc;
    }

    // valueSignature (OPTIONAL OctetString)
    absent = false;
    rc     = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
    {
        return rc;
    }
    if (absent)
    {
        hasValueSignature = false;
        valueSignatureLen = 0;
    }
    else
    {
        rc = Codec::ReadOctetString(bs, valueSignature, sizeof(valueSignature), valueSignatureLen);
        if (rc < 0)
        {
            LOG_WRN("ListEntry::Deserialize: read valueSignature failed (%d)", rc);
            return rc;
        }
        hasValueSignature = true;
    }

    return 0;
}

} // namespace Sml