/**
 * @file Parser.cpp
 * @author hoffy98
 * @brief Callback-driven stream-level SML message parser implementation.
 * @date 2026-05-10
 */
#include "Parser.h"

#include <zephyr/logging/log.h>
#include <zephyr/sys/crc.h>

#include "Codec.h"
#include "Message.h"

LOG_MODULE_REGISTER(sml_parser, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Parse
// ---------------------------------------------------------------------------

int Parser::Parse(Kite::ByteStream& bs, const ParserCallbacks& cbs) const
{
    while (bs.GetAvailable() > 0)
    {
        int rc = ParseOneMessage(bs, cbs);
        if (rc != 0)
        {
            return rc;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// ParseOneMessage
// ---------------------------------------------------------------------------

int Parser::ParseOneMessage(Kite::ByteStream& bs, const ParserCallbacks& cbs) const
{
    // Record start for per-message CRC16 computation.
    size_t startPos = bs.GetReadPos();

    // SML_Message = List(6)
    size_t count;
    int rc = Codec::ReadListHeader(bs, count);
    if (rc < 0)
    {
        LOG_WRN("Parser: ReadListHeader failed (%d)", rc);
        return rc;
    }
    if (count != 6)
    {
        LOG_WRN("Parser: expected SML_Message List(6), got List(%u)",
                static_cast<unsigned>(count));
        return -EINVAL;
    }

    // transactionId (OctetString)
    uint8_t transactionId[16];
    size_t transactionIdLen;
    rc = Codec::ReadOctetString(bs, transactionId, sizeof(transactionId), transactionIdLen);
    if (rc < 0)
    {
        LOG_WRN("Parser: read transactionId failed (%d)", rc);
        return rc;
    }

    // groupNo (Unsigned8)
    uint8_t groupNo;
    {
        uint64_t v;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, v, dLen);
        if (rc < 0)
        {
            LOG_WRN("Parser: read groupNo failed (%d)", rc);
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
            LOG_WRN("Parser: read abortOnError failed (%d)", rc);
            return rc;
        }
        (void)v;
    }

    // messageBody = List(2)
    size_t bodyCount;
    rc = Codec::ReadListHeader(bs, bodyCount);
    if (rc < 0)
    {
        LOG_WRN("Parser: read messageBody list failed (%d)", rc);
        return rc;
    }
    if (bodyCount != 2)
    {
        LOG_WRN("Parser: expected messageBody List(2), got List(%u)",
                static_cast<unsigned>(bodyCount));
        return -EINVAL;
    }

    // type tag — Unsigned32, may arrive compressed
    uint32_t typeTag;
    {
        uint64_t v;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, v, dLen);
        if (rc < 0)
        {
            LOG_WRN("Parser: read type tag failed (%d)", rc);
            return rc;
        }
        typeTag = static_cast<uint32_t>(v);
    }

    MessageType type = static_cast<MessageType>(typeTag);

    // Decode body and invoke callback; unknown types are skipped.
    switch (type)
    {
    case MessageType::PublicOpenReq:
    {
        PublicOpenReq msg;
        rc = msg.Deserialize(bs);
        if (rc < 0)
        {
            LOG_WRN("Parser: PublicOpenReq deserialize failed (%d)", rc);
            return rc;
        }
        size_t endPos = bs.GetReadPos();
        uint16_t crcExpected =
            crc16_itu_t(0xFFFF, bs.GetData() + startPos, endPos - startPos);
        uint64_t crcVal;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, crcVal, dLen);
        if (rc < 0)
            return rc;
        if (static_cast<uint16_t>(crcVal) != crcExpected)
        {
            LOG_WRN("Parser: PublicOpenReq CRC mismatch");
            return -EBADMSG;
        }
        uint8_t end;
        bs.Read(end);
        if (cbs.onPublicOpenReq)
        {
            rc = cbs.onPublicOpenReq(msg, cbs.ctx);
        }
        break;
    }
    case MessageType::PublicOpenRes:
    {
        PublicOpenRes msg;
        rc = msg.Deserialize(bs);
        if (rc < 0)
        {
            LOG_WRN("Parser: PublicOpenRes deserialize failed (%d)", rc);
            return rc;
        }
        size_t endPos = bs.GetReadPos();
        uint16_t crcExpected =
            crc16_itu_t(0xFFFF, bs.GetData() + startPos, endPos - startPos);
        uint64_t crcVal;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, crcVal, dLen);
        if (rc < 0)
            return rc;
        if (static_cast<uint16_t>(crcVal) != crcExpected)
        {
            LOG_WRN("Parser: PublicOpenRes CRC mismatch");
            return -EBADMSG;
        }
        uint8_t end;
        bs.Read(end);
        if (cbs.onPublicOpenRes)
        {
            rc = cbs.onPublicOpenRes(msg, cbs.ctx);
        }
        break;
    }
    case MessageType::PublicCloseReq:
    {
        PublicCloseReq msg;
        rc = msg.Deserialize(bs);
        if (rc < 0)
        {
            LOG_WRN("Parser: PublicCloseReq deserialize failed (%d)", rc);
            return rc;
        }
        size_t endPos = bs.GetReadPos();
        uint16_t crcExpected =
            crc16_itu_t(0xFFFF, bs.GetData() + startPos, endPos - startPos);
        uint64_t crcVal;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, crcVal, dLen);
        if (rc < 0)
            return rc;
        if (static_cast<uint16_t>(crcVal) != crcExpected)
        {
            LOG_WRN("Parser: PublicCloseReq CRC mismatch");
            return -EBADMSG;
        }
        uint8_t end;
        bs.Read(end);
        if (cbs.onPublicCloseReq)
        {
            rc = cbs.onPublicCloseReq(msg, cbs.ctx);
        }
        break;
    }
    case MessageType::PublicCloseRes:
    {
        PublicCloseRes msg;
        rc = msg.Deserialize(bs);
        if (rc < 0)
        {
            LOG_WRN("Parser: PublicCloseRes deserialize failed (%d)", rc);
            return rc;
        }
        size_t endPos = bs.GetReadPos();
        uint16_t crcExpected =
            crc16_itu_t(0xFFFF, bs.GetData() + startPos, endPos - startPos);
        uint64_t crcVal;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, crcVal, dLen);
        if (rc < 0)
            return rc;
        if (static_cast<uint16_t>(crcVal) != crcExpected)
        {
            LOG_WRN("Parser: PublicCloseRes CRC mismatch");
            return -EBADMSG;
        }
        uint8_t end;
        bs.Read(end);
        if (cbs.onPublicCloseRes)
        {
            rc = cbs.onPublicCloseRes(msg, cbs.ctx);
        }
        break;
    }
    case MessageType::GetListReq:
    {
        GetListReq msg;
        rc = msg.Deserialize(bs);
        if (rc < 0)
        {
            LOG_WRN("Parser: GetListReq deserialize failed (%d)", rc);
            return rc;
        }
        size_t endPos = bs.GetReadPos();
        uint16_t crcExpected =
            crc16_itu_t(0xFFFF, bs.GetData() + startPos, endPos - startPos);
        uint64_t crcVal;
        size_t dLen;
        rc = Codec::ReadUnsigned(bs, crcVal, dLen);
        if (rc < 0)
            return rc;
        if (static_cast<uint16_t>(crcVal) != crcExpected)
        {
            LOG_WRN("Parser: GetListReq CRC mismatch");
            return -EBADMSG;
        }
        uint8_t end;
        bs.Read(end);
        if (cbs.onGetListReq)
        {
            rc = cbs.onGetListReq(msg, cbs.ctx);
        }
        break;
    }
    case MessageType::GetListRes:
    {
        rc = ParseGetListRes(bs, startPos, cbs);
        break;
    }
    default:
        LOG_DBG("Parser: skipping unknown message type 0x%08x", typeTag);
        // Skip to end-of-message: consume crc16 + 0x00 marker.
        {
            uint64_t crcVal;
            size_t dLen;
            Codec::ReadUnsigned(bs, crcVal, dLen);
            uint8_t end;
            bs.Read(end);
        }
        break;
    }

    return rc;
}

// ---------------------------------------------------------------------------
// ParseGetListRes
// ---------------------------------------------------------------------------

int Parser::ParseGetListRes(Kite::ByteStream& bs, size_t startPos, const ParserCallbacks& cbs) const
{
    GetListRes header;

    // Deserialize fixed header fields + valList entries via a lambda-compatible
    // C callback that forwards to onListEntry.
    struct CallbackCtx
    {
        const ParserCallbacks* cbs;
        int result;
    };
    CallbackCtx cbCtx{ &cbs, 0 };

    auto entryCallback = [](const ListEntry& entry, void* ctx) -> int
    {
        auto* c = static_cast<CallbackCtx*>(ctx);
        if (c->cbs->onListEntry)
        {
            c->result = c->cbs->onListEntry(entry, c->cbs->ctx);
            return c->result;
        }
        return 0;
    };

    int rc = header.Deserialize(bs, entryCallback, &cbCtx);
    if (rc < 0)
    {
        LOG_WRN("Parser: GetListRes deserialize failed (%d)", rc);
        return rc;
    }
    if (cbCtx.result != 0)
    {
        return cbCtx.result;
    }

    // Verify CRC16 over everything from startPos through end of body.
    size_t endPos = bs.GetReadPos();
    uint16_t crcExpected = crc16_itu_t(0xFFFF, bs.GetData() + startPos, endPos - startPos);
    uint64_t crcVal;
    size_t dLen;
    rc = Codec::ReadUnsigned(bs, crcVal, dLen);
    if (rc < 0)
        return rc;
    if (static_cast<uint16_t>(crcVal) != crcExpected)
    {
        LOG_WRN("Parser: GetListRes CRC mismatch");
        return -EBADMSG;
    }
    uint8_t end;
    bs.Read(end);

    if (cbs.onGetListRes)
    {
        rc = cbs.onGetListRes(header, cbs.ctx);
    }
    return rc;
}

} // namespace Sml