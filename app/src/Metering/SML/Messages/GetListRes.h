/**
 * @file GetListRes.h
 * @author hoffy98
 * @brief SML_GetList.Res message body (List(7)) with callback-based valList handling.
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstddef>
#include <cstdint>

#include "../Types/ListEntry.h"
#include "../Types/Time.h"

namespace Sml
{

/**
 * @brief SML_GetList.Res message body — List(7).
 *
 * Wire layout:
 * @code
 *  [OctetString]  clientId        OPTIONAL
 *  [OctetString]  serverId        (required)
 *  [OctetString]  listName        OPTIONAL
 *  [SML_Time]     actSensorTime   OPTIONAL
 *  [SML_List]     valList         (variable-length list of ListEntry)
 *  [OctetString]  listSignature   OPTIONAL
 *  [SML_Time]     actGatewayTime  OPTIONAL
 * @endcode
 *
 * The variable-length @c valList cannot be stored inline without heap
 * allocation. Two callback conventions cover the two I/O directions:
 * - Deserialize: @p EntryCallback is invoked once per parsed ListEntry.
 * - Serialize:   @p EntryProvider is called repeatedly until it sets done=true.
 */
struct GetListRes
{
    static constexpr uint32_t kType = 0x00000701; /**< SML message type tag. */

    /**
     * @brief Callback invoked once per ListEntry during Deserialize.
     * @param entry The decoded list entry.
     * @param ctx   Caller-supplied context pointer.
     * @return 0 to continue, non-zero to abort parsing with that error code.
     */
    using EntryCallback = int (*)(const ListEntry& entry, void* ctx);

    /**
     * @brief Callback invoked repeatedly during Serialize to obtain the next entry.
     *
     * The implementation must populate @p entry and leave @p done false while
     * entries remain. When all entries have been provided, set @p done to true
     * (the contents of @p entry are ignored in that case).
     * @param entry Output parameter receiving the next ListEntry to encode.
     * @param done  Set to true by the callback to signal end of list.
     * @param ctx   Caller-supplied context pointer.
     * @return 0 on success, non-zero to abort serialization with that error code.
     */
    using EntryProvider = int (*)(ListEntry& entry, bool& done, void* ctx);

    bool    hasClientId  = false; /**< True when @p clientId is present on the wire. */
    uint8_t clientId[16] = {};
    size_t  clientIdLen  = 0;     /**< Number of valid bytes in @p clientId. */

    uint8_t serverId[16] = {};
    size_t  serverIdLen  = 0;     /**< Number of valid bytes in @p serverId. */

    bool    hasListName  = false; /**< True when @p listName is present on the wire. */
    uint8_t listName[6]  = {};
    size_t  listNameLen  = 0;     /**< Number of valid bytes in @p listName. */

    bool    hasActSensorTime = false; /**< True when @p actSensorTime is present. */
    Time actSensorTime;

    bool    hasListSignature  = false; /**< True when @p listSignature is present. */
    uint8_t listSignature[32] = {};
    size_t  listSignatureLen  = 0;     /**< Number of valid bytes in @p listSignature. */

    bool    hasActGatewayTime = false; /**< True when @p actGatewayTime is present. */
    Time actGatewayTime;

    /**
     * @brief Deserialize the List(7) body from @p bs, invoking @p onEntry for each valList entry.
     * @param bs      Stream to read from.
     * @param onEntry Callback invoked once per decoded ListEntry.
     * @param ctx     Opaque context pointer forwarded to @p onEntry.
     * @return 0 on success, negative errno on failure, or the first non-zero value from @p onEntry.
     */
    int Deserialize(Kite::ByteStream& bs, EntryCallback onEntry, void* ctx);

    /**
     * @brief Serialize the List(7) body into @p bs, using @p nextEntry to supply each valList entry.
     * @param bs        Stream to write into.
     * @param nextEntry Callback invoked repeatedly to obtain ListEntry values.
     * @param ctx       Opaque context pointer forwarded to @p nextEntry.
     * @return 0 on success, negative errno on failure, or the first non-zero value from @p nextEntry.
     */
    int Serialize(Kite::ByteStream& bs, EntryProvider nextEntry, void* ctx) const;
};

} // namespace Sml
