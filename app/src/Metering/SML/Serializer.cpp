/**
 * @file Serializer.cpp
 * @author hoffy98
 * @brief Builds complete SML payload files from message structs implementation.
 * @date 2026-05-10
 */
#include "Serializer.h"

#include <zephyr/logging/log.h>
#include <zephyr/sys/crc.h>

#include "Codec.h"

LOG_MODULE_REGISTER(sml_serializer, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Internal helper: serialize one non-GetListRes message with CRC
// ---------------------------------------------------------------------------

int Serializer::SerializeOneMessage(Kite::ByteStream& payload, const Message& msg) const
{
    return msg.Serialize(payload);
}

// ---------------------------------------------------------------------------
// Serialize (array of Message)
// ---------------------------------------------------------------------------

int Serializer::Serialize(Kite::ByteStream& payload, const Message* messages, size_t count) const
{
    for (size_t i = 0; i < count; ++i)
    {
        int rc = SerializeOneMessage(payload, messages[i]);
        if (rc < 0)
        {
            LOG_WRN("Serializer::Serialize: message %u failed (%d)",
                    static_cast<unsigned>(i), rc);
            return rc;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// BuildGetListRequest
// ---------------------------------------------------------------------------

int Serializer::BuildGetListRequest(Kite::ByteStream& payload,
                                    const PublicOpenReq& openReq,
                                    const GetListReq& getListReq,
                                    const PublicCloseReq& closeReq) const
{
    Message msgs[3];

    // PublicOpen.Req
    msgs[0].type               = MessageType::PublicOpenReq;
    msgs[0].body.publicOpenReq = openReq;

    // GetList.Req
    msgs[1].type            = MessageType::GetListReq;
    msgs[1].body.getListReq = getListReq;

    // PublicClose.Req
    msgs[2].type                = MessageType::PublicCloseReq;
    msgs[2].body.publicCloseReq = closeReq;

    return Serialize(payload, msgs, 3);
}

// ---------------------------------------------------------------------------
// SerializeGetListRes
// ---------------------------------------------------------------------------

int Serializer::SerializeGetListRes(Kite::ByteStream& payload,
                                    const Message& envelope,
                                    const GetListRes& header,
                                    GetListRes::EntryProvider nextEntry,
                                    void* ctx) const
{
    size_t startPos = payload.GetWritePos();

    // SML_Message List(6) header.
    int rc = Codec::WriteListHeader(payload, 6);
    if (rc < 0)
        return rc;

    // transactionId
    rc = Codec::WriteOctetString(payload, envelope.transactionId, envelope.transactionIdLen);
    if (rc < 0)
        return rc;

    // groupNo
    rc = Codec::WriteUnsigned8(payload, envelope.groupNo);
    if (rc < 0)
        return rc;

    // abortOnError
    rc = Codec::WriteUnsigned8(payload, envelope.abortOnError);
    if (rc < 0)
        return rc;

    // messageBody = List(2) CHOICE
    rc = Codec::WriteListHeader(payload, 2);
    if (rc < 0)
        return rc;

    rc = Codec::WriteUnsigned32(payload, static_cast<uint32_t>(MessageType::GetListRes));
    if (rc < 0)
        return rc;

    // GetListRes body (variable-length valList via callback)
    rc = header.Serialize(payload, nextEntry, ctx);
    if (rc < 0)
    {
        LOG_WRN("Serializer::SerializeGetListRes: body serialize failed (%d)", rc);
        return rc;
    }

    // CRC16 over all bytes from startPos to end of messageBody.
    size_t endPos = payload.GetWritePos();
    uint16_t computed =
        crc16_itu_t(0xFFFF, payload.GetData() + startPos, endPos - startPos);

    rc = Codec::WriteUnsigned16(payload, computed);
    if (rc < 0)
        return rc;

    return Codec::WriteEndOfMessage(payload);
}

} // namespace Sml