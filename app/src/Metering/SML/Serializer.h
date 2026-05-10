/**
 * @file Serializer.h
 * @author hoffy98
 * @brief Builds complete SML payload files from message structs into a ByteStream.
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstddef>

#include "Message.h"
#include "Messages/GetListRes.h"

namespace Sml
{

/**
 * @brief Builds complete SML payload files (sequences of SML_Messages) into a
 *        ByteStream, computing per-message CRC16 values.
 *
 * The payload ByteStream produced here must subsequently be passed to
 * Transport::Encode to obtain the final ESC-framed wire frame.
 */
class Serializer
{
public:
    /**
     * @brief Convenience: build a standard GetList request payload consisting of
     *        PublicOpen.Req → GetList.Req → PublicClose.Req.
     *
     * Transaction IDs and group numbers are taken from the fields already set on
     * each message struct. Per-message CRC16 values are computed and appended.
     * @param payload   Destination ByteStream for the SML payload (no framing).
     * @param openReq   Populated PublicOpenReq body.
     * @param getListReq Populated GetListReq body.
     * @param closeReq  Populated PublicCloseReq body.
     * @return 0 on success, -ENOSPC if @p payload runs out of space, other negative errno on failure.
     */
    int BuildGetListRequest(Kite::ByteStream& payload,
                            const PublicOpenReq& openReq,
                            const GetListReq& getListReq,
                            const PublicCloseReq& closeReq) const;

    /**
     * @brief Serialize an ordered sequence of @p count Message structures into @p payload.
     *
     * MessageType::GetListRes is not supported through this path; use
     * SerializeGetListRes() instead.
     * @param payload  Destination ByteStream for the SML payload.
     * @param messages Array of Message structures to encode.
     * @param count    Number of messages in @p messages.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& payload, const Message* messages, size_t count) const;

    /**
     * @brief Serialize one SML_GetList.Res message including its variable-length valList.
     *
     * @param payload    Destination ByteStream for the SML payload.
     * @param envelope   Message supplying transactionId, groupNo, and abortOnError.
     *                   Its @p type field must be MessageType::GetListRes.
     * @param header     GetListRes struct supplying the fixed header fields
     *                   (serverId, optional timestamps, etc.).
     * @param nextEntry  Callback invoked repeatedly to obtain each ListEntry;
     *                   sets @p done to true to signal end of list.
     * @param ctx        Opaque context pointer forwarded to @p nextEntry.
     * @return 0 on success, negative errno on failure, or the first non-zero value from @p nextEntry.
     */
    int SerializeGetListRes(Kite::ByteStream& payload,
                            const Message& envelope,
                            const GetListRes& header,
                            GetListRes::EntryProvider nextEntry,
                            void* ctx) const;

private:
    /**
     * @brief Serialize a single Message (non-GetListRes) into @p payload.
     * @param payload Destination ByteStream.
     * @param msg     Message to encode.
     * @return 0 on success, negative errno on failure.
     */
    int SerializeOneMessage(Kite::ByteStream& payload, const Message& msg) const;
};

} // namespace Sml
