/**
 * @file Message.cpp
 * @author hoffy98
 * @brief SML_Message envelope List(6) – serialize / deserialize implementation.
 * @date 2026-05-10
 */
#include "Message.h"

#include <zephyr/logging/log.h>
#include <zephyr/sys/crc.h>

#include "Codec.h"

LOG_MODULE_REGISTER(sml_message, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

/**
 * SML per-message CRC16: CCITT polynomial 0x1021, initial value 0xFFFF,
 * no input/output reflection (CRC-16/CCITT-FALSE, DIN EN 62056-46).
 */
static uint16_t ComputeMessageCrc(const uint8_t* data, size_t len)
{
    return crc16_itu_t(0xFFFF, data, len);
}

// ---------------------------------------------------------------------------
// Serialize
// ---------------------------------------------------------------------------

int Message::Serialize(Kite::ByteStream& bs) const
{
    if (type == MessageType::GetListRes || type == MessageType::Unknown)
    {
        LOG_WRN("Message::Serialize: unsupported type 0x%08x", static_cast<unsigned>(type));
        return -EINVAL;
    }

    // Record start of message — CRC covers from this byte onwards.
    size_t startPos = bs.GetWritePos();

    // List(6) envelope header.
    int rc = Codec::WriteListHeader(bs, 6);
    if (rc < 0)
        return rc;

    // transactionId (OctetString)
    rc = Codec::WriteOctetString(bs, transactionId, transactionIdLen);
    if (rc < 0)
        return rc;

    // groupNo (Unsigned8)
    rc = Codec::WriteUnsigned8(bs, groupNo);
    if (rc < 0)
        return rc;

    // abortOnError (Unsigned8)
    rc = Codec::WriteUnsigned8(bs, abortOnError);
    if (rc < 0)
        return rc;

    // messageBody = List(2) CHOICE: { Unsigned32 tag, body }
    rc = Codec::WriteListHeader(bs, 2);
    if (rc < 0)
        return rc;

    rc = Codec::WriteUnsigned32(bs, static_cast<uint32_t>(type));
    if (rc < 0)
        return rc;

    switch (type)
    {
    case MessageType::PublicOpenReq:
        rc = body.publicOpenReq.Serialize(bs);
        break;
    case MessageType::PublicOpenRes:
        rc = body.publicOpenRes.Serialize(bs);
        break;
    case MessageType::PublicCloseReq:
        rc = body.publicCloseReq.Serialize(bs);
        break;
    case MessageType::PublicCloseRes:
        rc = body.publicCloseRes.Serialize(bs);
        break;
    case MessageType::GetListReq:
        rc = body.getListReq.Serialize(bs);
        break;
    default:
        return -EINVAL;
    }
    if (rc < 0)
    {
        LOG_WRN("Message::Serialize: body serialization failed (%d)", rc);
        return rc;
    }

    // Compute CRC16 over all bytes from startPos to end of messageBody.
    size_t endPos = bs.GetWritePos();
    uint16_t computed = ComputeMessageCrc(bs.GetData() + startPos, endPos - startPos);

    // Write crc16 as TL-encoded Unsigned16.
    rc = Codec::WriteUnsigned16(bs, computed);
    if (rc < 0)
        return rc;

    // Write endOfSmlMsg marker (0x00).
    return Codec::WriteEndOfMessage(bs);
}

// ---------------------------------------------------------------------------
// Deserialize
// ---------------------------------------------------------------------------

int Message::Deserialize(Kite::ByteStream& bs)
{
    // Record start of message — CRC covers from this byte onwards.
    size_t startPos = bs.GetReadPos();

    size_t count;
    int rc = Codec::ReadListHeader(bs, count);
    if (rc < 0)
    {
        LOG_WRN("Message::Deserialize: ReadListHeader failed (%d)", rc);
        return rc;
    }
    if (count != 6)
    {
        LOG_WRN("Message::Deserialize: expected List(6), got List(%u)",
                static_cast<unsigned>(count));
        return -EINVAL;
    }

    // transactionId (OctetString)
    rc = Codec::ReadOctetString(bs, transactionId, sizeof(transactionId), transactionIdLen);
    if (rc < 0)
    {
        LOG_WRN("Message::Deserialize: read transactionId failed (%d)", rc);
        return rc;
    }

    // groupNo (Unsigned8)
    {
        uint64_t v;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, v, dLen);
        if (rc < 0)
        {
            LOG_WRN("Message::Deserialize: read groupNo failed (%d)", rc);
            return rc;
        }
        groupNo = static_cast<uint8_t>(v);
    }

    // abortOnError (Unsigned8)
    {
        uint64_t v;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, v, dLen);
        if (rc < 0)
        {
            LOG_WRN("Message::Deserialize: read abortOnError failed (%d)", rc);
            return rc;
        }
        abortOnError = static_cast<uint8_t>(v);
    }

    // messageBody = List(2) CHOICE: { Unsigned32 tag (possibly compressed), body }
    size_t bodyCount;
    rc = Codec::ReadListHeader(bs, bodyCount);
    if (rc < 0)
    {
        LOG_WRN("Message::Deserialize: read messageBody list failed (%d)", rc);
        return rc;
    }
    if (bodyCount != 2)
    {
        LOG_WRN("Message::Deserialize: expected messageBody List(2), got "
                "List(%u)",
                static_cast<unsigned>(bodyCount));
        return -EINVAL;
    }

    // Tag is Unsigned32 but may arrive compressed (Unsigned8/16) on the wire.
    {
        uint64_t tagVal;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, tagVal, dLen);
        if (rc < 0)
        {
            LOG_WRN("Message::Deserialize: read tag failed (%d)", rc);
            return rc;
        }
        type = static_cast<MessageType>(static_cast<uint32_t>(tagVal));
    }

    switch (type)
    {
    case MessageType::PublicOpenReq:
        body.publicOpenReq = PublicOpenReq{};
        rc                 = body.publicOpenReq.Deserialize(bs);
        break;
    case MessageType::PublicOpenRes:
        body.publicOpenRes = PublicOpenRes{};
        rc                 = body.publicOpenRes.Deserialize(bs);
        break;
    case MessageType::PublicCloseReq:
        body.publicCloseReq = PublicCloseReq{};
        rc                  = body.publicCloseReq.Deserialize(bs);
        break;
    case MessageType::PublicCloseRes:
        body.publicCloseRes = PublicCloseRes{};
        rc                  = body.publicCloseRes.Deserialize(bs);
        break;
    case MessageType::GetListReq:
        body.getListReq = GetListReq{};
        rc              = body.getListReq.Deserialize(bs);
        break;
    case MessageType::GetListRes:
        // GetListRes has a variable-length valList; use Parser instead.
        LOG_WRN("Message::Deserialize: GetListRes requires Parser, not "
                "supported here");
        return -ENOTSUP;
    default:
        LOG_WRN("Message::Deserialize: unknown message type 0x%08x",
                static_cast<unsigned>(type));
        return -EINVAL;
    }
    if (rc < 0)
    {
        LOG_WRN("Message::Deserialize: body deserialization failed (%d)", rc);
        return rc;
    }

    // CRC covers everything from startPos through the last byte of messageBody.
    size_t endPos = bs.GetReadPos();
    uint16_t expectedCrc = ComputeMessageCrc(bs.GetData() + startPos, endPos - startPos);

    // Read and verify crc16 (TL-encoded Unsigned16).
    {
        uint64_t crcVal;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, crcVal, dLen);
        if (rc < 0)
        {
            LOG_WRN("Message::Deserialize: read crc16 failed (%d)", rc);
            return rc;
        }
        crc16 = static_cast<uint16_t>(crcVal);
    }
    if (crc16 != expectedCrc)
    {
        LOG_WRN("Message::Deserialize: CRC mismatch: got 0x%04x, expected "
                "0x%04x",
                crc16, expectedCrc);
        return -EBADMSG;
    }

    // Read and verify endOfSmlMsg marker (raw 0x00 byte).
    {
        uint8_t endMarker;
        rc = bs.Read(endMarker);
        if (rc < 0)
        {
            LOG_WRN("Message::Deserialize: read endOfSmlMsg failed (%d)", rc);
            return rc;
        }
        if (endMarker != 0x00)
        {
            LOG_WRN("Message::Deserialize: expected 0x00 endOfSmlMsg, got "
                    "0x%02x",
                    endMarker);
            return -EBADMSG;
        }
    }

    return 0;
}

} // namespace Sml