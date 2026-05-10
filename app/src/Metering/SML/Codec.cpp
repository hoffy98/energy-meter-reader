/**
 * @file Codec.cpp
 * @author hoffy98
 * @brief Low-level stateless TL-field encode / decode helpers for the SML binary protocol.
 * @date 2026-05-10
 */
#include "Codec.h"

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(sml_codec, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Decode
// ---------------------------------------------------------------------------

int Codec::ReadTL(Kite::ByteStream& bs, Type& type, size_t& dataLen)
{
    uint8_t tlByte;
    int rc = bs.Read(tlByte);
    if (rc < 0)
    {
        LOG_DBG("ReadTL: empty stream (%d)", rc);
        return rc;
    }

    // Bits 6–4 encode the type; bit 7 is the "more TL bytes follow" flag.
    type       = static_cast<Type>((tlByte & 0x70) >> 4);
    size_t len = tlByte & 0x0F;

    while (tlByte & 0x80)
    {
        rc = bs.Read(tlByte);
        if (rc < 0)
        {
            LOG_DBG("ReadTL: truncated multi-byte TL (%d)", rc);
            return rc;
        }
        len = (len << 4) | (tlByte & 0x0F);
    }

    // For List: len = child element count.
    // For all other types: len = total bytes including the TL byte itself,
    // so the number of following data bytes is len - 1.
    dataLen = (type == Type::List) ? len : ((len > 0) ? (len - 1) : 0);
    return 0;
}

int Codec::ReadAbsent(Kite::ByteStream& bs, bool& absent)
{
    uint8_t b;
    int rc = bs.Peek(b);
    if (rc < 0)
    {
        LOG_DBG("ReadAbsent: empty stream (%d)", rc);
        return rc;
    }

    if (b == 0x01)
    {
        bs.SkipRead(1);
        absent = true;
    }
    else
    {
        absent = false;
    }
    return 0;
}

int Codec::ReadOctetString(Kite::ByteStream& bs, uint8_t* buf, size_t bufCap, size_t& len)
{
    Type type;
    size_t dlen;
    int rc = ReadTL(bs, type, dlen);
    if (rc < 0)
        return rc;

    if (type != Type::OctetString)
    {
        LOG_DBG("ReadOctetString: expected OctetString, got type 0x%02x",
                static_cast<uint8_t>(type));
        return -EINVAL;
    }

    if (dlen > bufCap)
    {
        LOG_WRN("ReadOctetString: buffer too small (need %zu, have %zu)", dlen, bufCap);
        return -ENOSPC;
    }

    if (dlen > 0)
    {
        rc = bs.Read(buf, dlen);
        if (rc < 0)
        {
            LOG_DBG("ReadOctetString: read error (%d)", rc);
            return rc;
        }
    }

    len = dlen;
    return 0;
}

int Codec::ReadListHeader(Kite::ByteStream& bs, size_t& count)
{
    Type type;
    size_t cnt;
    int rc = ReadTL(bs, type, cnt);
    if (rc < 0)
        return rc;

    if (type != Type::List)
    {
        LOG_DBG("ReadListHeader: expected List, got type 0x%02x",
                static_cast<uint8_t>(type));
        return -EINVAL;
    }

    count = cnt;
    return 0;
}

int Codec::ReadUnsigned(Kite::ByteStream& bs, uint64_t& value, size_t& dataLen)
{
    Type type;
    size_t dlen;
    int rc = ReadTL(bs, type, dlen);
    if (rc < 0)
        return rc;

    if (type != Type::Unsigned)
    {
        LOG_DBG("ReadUnsigned: expected Unsigned, got type 0x%02x",
                static_cast<uint8_t>(type));
        return -EINVAL;
    }

    if (dlen == 0 || dlen > 8)
    {
        LOG_DBG("ReadUnsigned: unexpected data length %zu", dlen);
        return -EINVAL;
    }

    // Accumulate bytes big-endian.  SML permits leading-zero compression,
    // so dlen may be smaller than the canonical width.
    uint64_t v = 0;
    for (size_t i = 0; i < dlen; ++i)
    {
        uint8_t b;
        rc = bs.Read(b);
        if (rc < 0)
        {
            LOG_DBG("ReadUnsigned: read error at byte %zu (%d)", i, rc);
            return rc;
        }
        v = (v << 8) | b;
    }

    value   = v;
    dataLen = dlen;
    return 0;
}

int Codec::ReadInteger(Kite::ByteStream& bs, int64_t& value, size_t& dataLen)
{
    Type type;
    size_t dlen;
    int rc = ReadTL(bs, type, dlen);
    if (rc < 0)
        return rc;

    if (type != Type::Integer)
    {
        LOG_DBG("ReadInteger: expected Integer, got type 0x%02x",
                static_cast<uint8_t>(type));
        return -EINVAL;
    }

    if (dlen == 0 || dlen > 8)
    {
        LOG_DBG("ReadInteger: unexpected data length %zu", dlen);
        return -EINVAL;
    }

    // Read the first byte and sign-extend it to fill the upper bits.
    // Subsequent bytes are then shifted in from the right.
    // This correctly handles SML leading-sign-byte compression.
    uint8_t firstByte;
    rc = bs.Read(firstByte);
    if (rc < 0)
    {
        LOG_DBG("ReadInteger: read error (%d)", rc);
        return rc;
    }

    uint64_t raw = (firstByte & 0x80) ? (UINT64_C(0xFFFFFFFFFFFFFF00) | firstByte) :
                                        static_cast<uint64_t>(firstByte);

    for (size_t i = 1; i < dlen; ++i)
    {
        uint8_t b;
        rc = bs.Read(b);
        if (rc < 0)
        {
            LOG_DBG("ReadInteger: read error at byte %zu (%d)", i, rc);
            return rc;
        }
        raw = (raw << 8) | b;
    }

    value   = static_cast<int64_t>(raw);
    dataLen = dlen;
    return 0;
}

int Codec::ReadBoolean(Kite::ByteStream& bs, bool& value)
{
    Type type;
    size_t dlen;
    int rc = ReadTL(bs, type, dlen);
    if (rc < 0)
        return rc;

    if (type != Type::Boolean || dlen != 1)
    {
        LOG_DBG("ReadBoolean: unexpected type/length (type=0x%02x, dlen=%zu)",
                static_cast<uint8_t>(type), dlen);
        return -EINVAL;
    }

    uint8_t b;
    rc = bs.Read(b);
    if (rc < 0)
    {
        LOG_DBG("ReadBoolean: read error (%d)", rc);
        return rc;
    }

    value = (b != 0x00);
    return 0;
}

// ---------------------------------------------------------------------------
// Encode
// ---------------------------------------------------------------------------

int Codec::WriteAbsent(Kite::ByteStream& bs)
{
    // Absent OPTIONAL field = OctetString with total length 1 (0 data bytes)
    return bs.Write(static_cast<uint8_t>(0x01));
}

int Codec::WriteEndOfMessage(Kite::ByteStream& bs)
{
    return bs.Write(static_cast<uint8_t>(0x00));
}

int Codec::WriteListHeader(Kite::ByteStream& bs, uint8_t count)
{
    // List TL byte: type=0b111 (bits 6-4) → upper nibble = 0x7, lower nibble = count
    return bs.Write(static_cast<uint8_t>(0x70 | (count & 0x0F)));
}

int Codec::WriteOctetString(Kite::ByteStream& bs, const uint8_t* data, size_t len)
{
    // "total" includes the TL byte itself.
    const size_t total = len + 1;
    int rc;

    if (total <= 0x0F)
    {
        // Single TL byte: bits 7=0 (no more), 6-4=000 (OctetString), 3-0=total
        rc = bs.Write(static_cast<uint8_t>(total));
        if (rc < 0)
            return rc;
    }
    else if (total <= 0xFF)
    {
        // Two-byte TL: first byte has bit 7=1 (more follows), type bits=000,
        // upper nibble of total; second byte has bit 7=0, lower nibble of total.
        rc = bs.Write(static_cast<uint8_t>(0x80 | ((total >> 4) & 0x0F)));
        if (rc < 0)
            return rc;
        rc = bs.Write(static_cast<uint8_t>(total & 0x0F));
        if (rc < 0)
            return rc;
    }
    else
    {
        LOG_WRN("WriteOctetString: length %zu exceeds 2-byte TL capacity", len);
        return -EINVAL;
    }

    if (len == 0)
        return 0;

    return bs.Write(data, len);
}

int Codec::WriteBoolean(Kite::ByteStream& bs, bool value)
{
    // TL=0x42: type=Boolean (0b100), total=2 (1 TL + 1 data byte)
    int rc = bs.Write(static_cast<uint8_t>(0x42));
    if (rc < 0)
        return rc;
    return bs.Write(static_cast<uint8_t>(value ? 0xFF : 0x00));
}

int Codec::WriteUnsigned8(Kite::ByteStream& bs, uint8_t value)
{
    // TL=0x62: Unsigned, total=2
    int rc = bs.Write(static_cast<uint8_t>(0x62));
    if (rc < 0)
        return rc;
    return bs.Write(value);
}

int Codec::WriteUnsigned16(Kite::ByteStream& bs, uint16_t value)
{
    // TL=0x63: Unsigned, total=3 (1 TL + 2 data bytes), big-endian
    int rc = bs.Write(static_cast<uint8_t>(0x63));
    if (rc < 0)
        return rc;
    rc = bs.Write(static_cast<uint8_t>((value >> 8) & 0xFF));
    if (rc < 0)
        return rc;
    return bs.Write(static_cast<uint8_t>(value & 0xFF));
}

int Codec::WriteUnsigned32(Kite::ByteStream& bs, uint32_t value)
{
    // TL=0x65: Unsigned, total=5 (1 TL + 4 data bytes), big-endian
    int rc = bs.Write(static_cast<uint8_t>(0x65));
    if (rc < 0)
        return rc;
    for (int shift = 24; shift >= 0; shift -= 8)
    {
        rc = bs.Write(static_cast<uint8_t>((value >> shift) & 0xFF));
        if (rc < 0)
            return rc;
    }
    return 0;
}

int Codec::WriteUnsigned64(Kite::ByteStream& bs, uint64_t value)
{
    // TL=0x69: Unsigned, total=9 (1 TL + 8 data bytes), big-endian
    int rc = bs.Write(static_cast<uint8_t>(0x69));
    if (rc < 0)
        return rc;
    for (int shift = 56; shift >= 0; shift -= 8)
    {
        rc = bs.Write(static_cast<uint8_t>((value >> shift) & 0xFF));
        if (rc < 0)
            return rc;
    }
    return 0;
}

int Codec::WriteInteger8(Kite::ByteStream& bs, int8_t value)
{
    // TL=0x52: Integer, total=2
    int rc = bs.Write(static_cast<uint8_t>(0x52));
    if (rc < 0)
        return rc;
    return bs.Write(static_cast<uint8_t>(value));
}

int Codec::WriteInteger16(Kite::ByteStream& bs, int16_t value)
{
    // TL=0x53: Integer, total=3 (1 TL + 2 data bytes), big-endian
    const uint16_t u = static_cast<uint16_t>(value);
    int rc           = bs.Write(static_cast<uint8_t>(0x53));
    if (rc < 0)
        return rc;
    rc = bs.Write(static_cast<uint8_t>((u >> 8) & 0xFF));
    if (rc < 0)
        return rc;
    return bs.Write(static_cast<uint8_t>(u & 0xFF));
}

int Codec::WriteInteger32(Kite::ByteStream& bs, int32_t value)
{
    // TL=0x55: Integer, total=5 (1 TL + 4 data bytes), big-endian
    const uint32_t u = static_cast<uint32_t>(value);
    int rc           = bs.Write(static_cast<uint8_t>(0x55));
    if (rc < 0)
        return rc;
    for (int shift = 24; shift >= 0; shift -= 8)
    {
        rc = bs.Write(static_cast<uint8_t>((u >> shift) & 0xFF));
        if (rc < 0)
            return rc;
    }
    return 0;
}

int Codec::WriteInteger64(Kite::ByteStream& bs, int64_t value)
{
    // TL=0x59: Integer, total=9 (1 TL + 8 data bytes), big-endian
    const uint64_t u = static_cast<uint64_t>(value);
    int rc           = bs.Write(static_cast<uint8_t>(0x59));
    if (rc < 0)
        return rc;
    for (int shift = 56; shift >= 0; shift -= 8)
    {
        rc = bs.Write(static_cast<uint8_t>((u >> shift) & 0xFF));
        if (rc < 0)
            return rc;
    }
    return 0;
}

} // namespace Sml