/**
 * @file Parser.h
 * @author hoffy98
 * @brief Callback-driven stream-level SML message parser.
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include "Types/ListEntry.h"
#include "Messages/GetListReq.h"
#include "Messages/GetListRes.h"
#include "Messages/PublicClose.h"
#include "Messages/PublicOpenReq.h"
#include "Messages/PublicOpenRes.h"

namespace Sml
{

/**
 * @brief Typed callbacks invoked by Parser for each decoded SML_Message.
 *
 * Any function pointer may be left nullptr to silently skip that message type.
 * Returning a non-zero value from any callback aborts the parse with that code.
 * All callbacks share the single @p ctx pointer set on this struct.
 */
struct ParserCallbacks
{
    int (*onPublicOpenReq)(const PublicOpenReq&, void* ctx) = nullptr; /**< Called for each SML_PublicOpen.Req. */
    int (*onPublicOpenRes)(const PublicOpenRes&, void* ctx) = nullptr; /**< Called for each SML_PublicOpen.Res. */
    int (*onPublicCloseReq)(const PublicCloseReq&, void* ctx) = nullptr; /**< Called for each SML_PublicClose.Req. */
    int (*onPublicCloseRes)(const PublicCloseRes&, void* ctx) = nullptr; /**< Called for each SML_PublicClose.Res. */
    int (*onGetListReq)(const GetListReq&, void* ctx) = nullptr; /**< Called for each SML_GetList.Req. */

    /**
     * @brief Called once with the GetListRes header fields before any list entries.
     *
     * Invoked during the same parse pass as @p onListEntry.
     */
    int (*onGetListRes)(const GetListRes&, void* ctx) = nullptr;

    /**
     * @brief Called once per ListEntry inside a SML_GetList.Res valList.
     *
     * Invoked interleaved with @p onGetListRes during the same parse pass.
     */
    int (*onListEntry)(const ListEntry&, void* ctx) = nullptr;

    void* ctx = nullptr; /**< Opaque context pointer forwarded to every callback. */
};

/**
 * @brief Stream-level SML message parser.
 *
 * Operates on an already de-framed (transport-stripped) payload ByteStream.
 * Invokes typed callbacks for each decoded message; no message array is built.
 * GetListRes is fully supported via @p onGetListRes + @p onListEntry.
 */
class Parser
{
public:
    /**
     * @brief Parse all SML_Messages from @p bs until the stream is exhausted.
     *
     * Stops on the first parse error, CRC failure, or non-zero callback return.
     * Per-message CRC16 is verified before the corresponding callback is
     * invoked. Unknown message types are skipped silently.
     * @param bs  Payload ByteStream (transport layer already stripped).
     * @param cbs Set of callbacks to invoke for each message type.
     * @return 0 on success, -EBADMSG on a CRC failure, or the first non-zero
     *         value returned by a callback.
     */
    int Parse(Kite::ByteStream& bs, const ParserCallbacks& cbs) const;

private:
    /**
     * @brief Parse and dispatch exactly one SML_Message from @p bs.
     * @param bs  Stream positioned at the start of a SML_Message List(6) TL byte.
     * @param cbs Callbacks to invoke.
     * @return 0 on success, negative errno on failure.
     */
    int ParseOneMessage(Kite::ByteStream& bs, const ParserCallbacks& cbs) const;

    /**
     * @brief Parse a SML_GetList.Res body (fields + valList) and verify its CRC16.
     * @param bs       Stream positioned at the start of the GetListRes body.
     * @param startPos Read-position of the enclosing SML_Message List TL byte (for CRC).
     * @param cbs      Callbacks; invokes @p onListEntry once per entry.
     * @return 0 on success, negative errno on failure.
     */
    int ParseGetListRes(Kite::ByteStream& bs, size_t startPos, const ParserCallbacks& cbs) const;
};

} // namespace Sml
