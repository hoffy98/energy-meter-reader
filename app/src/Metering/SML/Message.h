/**
 * @file Message.h
 * @author hoffy98
 * @brief SML_Message outer envelope (List(6)) with per-message CRC16.
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstddef>
#include <cstdint>

#include "Messages/GetListReq.h"
#include "Messages/GetListRes.h"
#include "Messages/PublicClose.h"
#include "Messages/PublicOpenReq.h"
#include "Messages/PublicOpenRes.h"

namespace Sml
{

/**
 * @brief All supported SML message type tags.
 *
 * These are the Unsigned32 CHOICE tags encoded inside the messageBody List(2).
 */
enum class MessageType : uint32_t
{
    PublicOpenReq  = 0x00000100,
    PublicOpenRes  = 0x00000101,
    PublicCloseReq = 0x00000200,
    PublicCloseRes = 0x00000201,
    GetListReq     = 0x00000700,
    GetListRes     = 0x00000701,
    Unknown        = 0xFFFFFFFF,
};

/**
 * @brief Discriminated union holding the parsed body of one SML_Message.
 *
 * GetListRes is intentionally excluded: its variable-length valList
 * requires a callback and must be handled through Parser.
 */
union MessageBody
{
    PublicOpenReq publicOpenReq;
    PublicOpenRes publicOpenRes;
    PublicCloseReq publicCloseReq;
    PublicCloseRes publicCloseRes;
    GetListReq getListReq;

    MessageBody()
    {
    }
    ~MessageBody()
    {
    }
};

/**
 * @brief Full SML_Message envelope — List(6).
 *
 * Wire layout:
 * @code
 *  [OctetString]  transactionId
 *  [Unsigned8]    groupNo
 *  [Unsigned8]    abortOnError
 *  [List(2)]      messageBody   — CHOICE: { Unsigned32 tag, List(N) content }
 *  [Unsigned16]   crc16         — covers 0x76 TL byte through last body byte
 *  0x00           endOfSmlMsg
 * @endcode
 *
 * Message computes and appends the per-message CRC16 on Serialize and
 * verifies it on Deserialize.
 */
struct Message
{
    uint8_t transactionId[16] = {};
    size_t transactionIdLen = 0; /**< Number of valid bytes in @p transactionId. */
    uint8_t groupNo      = 0;    /**< Message group number (0 = no grouping). */
    uint8_t abortOnError = 0;    /**< Abort-on-error policy byte. */
    MessageType type = MessageType::Unknown; /**< Decoded message type tag. */
    MessageBody body = {}; /**< Active body; valid member determined by @p type. */
    uint16_t crc16 = 0; /**< Computed on Serialize; verified on Deserialize. */

    /**
     * @brief Serialize the complete List(6) envelope into @p bs.
     *
     * Computes and appends the per-message CRC16 and the endOfSmlMsg marker.
     * MessageType::GetListRes is not supported here; use Serializer instead.
     * @param bs Stream to write into.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& bs) const;

    /**
     * @brief Deserialize a complete List(6) envelope from @p bs and verify the CRC16.
     *
     * MessageType::GetListRes is not supported here; use Parser instead.
     * @param bs Stream to read from.
     * @return 0 on success, -EBADMSG on CRC failure, other negative errno on parse errors.
     */
    int Deserialize(Kite::ByteStream& bs);
};

} // namespace Sml
