/**
 * @file Value.cpp
 * @author hoffy98
 * @brief SML_Value IMPLICIT CHOICE – serialize / deserialize implementation.
 * @date 2026-05-10
 */
#include "Value.h"

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(sml_value, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Serialize
// ---------------------------------------------------------------------------

int Value::Serialize(Kite::ByteStream& bs) const
{
    switch (type)
    {
    case ValueType::Absent:
        return Codec::WriteAbsent(bs);

    case ValueType::OctetString:
        return Codec::WriteOctetString(bs, strData, strLen);

    case ValueType::Boolean:
        return Codec::WriteBoolean(bs, boolean);

    case ValueType::Int8:
        return Codec::WriteInteger8(bs, i8);

    case ValueType::Int16:
        return Codec::WriteInteger16(bs, i16);

    case ValueType::Int32:
        return Codec::WriteInteger32(bs, i32);

    case ValueType::Int64:
        return Codec::WriteInteger64(bs, i64);

    case ValueType::Uint8:
        return Codec::WriteUnsigned8(bs, u8);

    case ValueType::Uint16:
        return Codec::WriteUnsigned16(bs, u16);

    case ValueType::Uint32:
        return Codec::WriteUnsigned32(bs, u32);

    case ValueType::Uint64:
        return Codec::WriteUnsigned64(bs, u64);

    default:
        LOG_WRN("Value::Serialize: unknown type %d", static_cast<int>(type));
        return -EINVAL;
    }
}

// ---------------------------------------------------------------------------
// Deserialize
// ---------------------------------------------------------------------------

int Value::Deserialize(Kite::ByteStream& bs)
{
    // Absent optional: 0x01 (OctetString TL with zero data bytes).
    bool absent = false;
    int rc = Codec::ReadAbsent(bs, absent);
    if (rc < 0)
    {
        return rc;
    }
    if (absent)
    {
        type = ValueType::Absent;
        return 0;
    }

    // Peek at the TL byte to determine the value type without consuming it,
    // then delegate to the appropriate Codec read method.
    uint8_t tlByte;
    rc = bs.Peek(tlByte);
    if (rc < 0)
    {
        LOG_WRN("Value::Deserialize: empty stream");
        return rc;
    }

    // Bits 6-4 hold the type nibble (bit 7 is the "more TL bytes" flag).
    uint8_t typeNibble = (tlByte >> 4) & 0x07u;

    if (typeNibble == static_cast<uint8_t>(Type::OctetString))
    {
        Type t;
        size_t dLen;
        rc = Codec::ReadTL(bs, t, dLen);
        if (rc < 0)
        {
            return rc;
        }
        // Zero-copy: expose a view into the ByteStream buffer directly.
        type    = ValueType::OctetString;
        strData = bs.GetData() + bs.GetReadPos();
        strLen  = dLen;
        return bs.SkipRead(dLen);
    }

    if (typeNibble == static_cast<uint8_t>(Type::Boolean))
    {
        bool b;
        rc = Codec::ReadBoolean(bs, b);
        if (rc < 0)
        {
            return rc;
        }
        type    = ValueType::Boolean;
        boolean = b;
        return 0;
    }

    if (typeNibble == static_cast<uint8_t>(Type::Integer))
    {
        int64_t v;
        size_t dLen;
        rc = Codec::ReadInteger(bs, v, dLen);
        if (rc < 0)
        {
            return rc;
        }
        // Leading sign bytes may be omitted (SML spec §x): map to the
        // smallest canonical type whose width >= dLen.
        if (dLen == 1)
        {
            type = ValueType::Int8;
            i8   = static_cast<int8_t>(v);
        }
        else if (dLen == 2)
        {
            type = ValueType::Int16;
            i16  = static_cast<int16_t>(v);
        }
        else if (dLen <= 4)
        {
            type = ValueType::Int32;
            i32  = static_cast<int32_t>(v);
        }
        else if (dLen <= 8)
        {
            type = ValueType::Int64;
            i64  = v;
        }
        else
        {
            LOG_WRN("Value::Deserialize: unexpected Integer dLen %u", static_cast<unsigned>(dLen));
            return -EINVAL;
        }
        return 0;
    }

    if (typeNibble == static_cast<uint8_t>(Type::Unsigned))
    {
        uint64_t v;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, v, dLen);
        if (rc < 0)
        {
            return rc;
        }
        // Leading zero bytes may be omitted (SML spec §x): map to the
        // smallest canonical type whose width >= dLen.
        if (dLen == 1)
        {
            type = ValueType::Uint8;
            u8   = static_cast<uint8_t>(v);
        }
        else if (dLen == 2)
        {
            type = ValueType::Uint16;
            u16  = static_cast<uint16_t>(v);
        }
        else if (dLen <= 4)
        {
            type = ValueType::Uint32;
            u32  = static_cast<uint32_t>(v);
        }
        else if (dLen <= 8)
        {
            type = ValueType::Uint64;
            u64  = v;
        }
        else
        {
            LOG_WRN("Value::Deserialize: unexpected Unsigned dLen %u", static_cast<unsigned>(dLen));
            return -EINVAL;
        }
        return 0;
    }

    LOG_WRN("Value::Deserialize: unsupported TL type nibble 0x%02x", typeNibble);
    return -EINVAL;
}

} // namespace Sml