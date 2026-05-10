/**
 * @file PublicOpenRes.h
 * @author hoffy98
 * @brief SML_PublicOpen.Res message body (List(6)).
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstddef>
#include <cstdint>

#include "../Types/Time.h"

namespace Sml
{

/**
 * @brief SML_PublicOpen.Res message body — List(6).
 *
 * Wire layout:
 * @code
 *  [OctetString]  codepage    OPTIONAL  (default: ISO 8859-15)
 *  [OctetString]  clientId    OPTIONAL
 *  [OctetString]  reqFileId             (unique file ID echoed from request)
 *  [OctetString]  serverId              (meter ID)
 *  [SML_Time]     refTime     OPTIONAL
 *  [Unsigned8]    smlVersion  OPTIONAL  (default: 1)
 * @endcode
 */
struct PublicOpenRes
{
    static constexpr uint32_t kType = 0x00000101; /**< SML message type tag. */

    bool hasCodepage = false; /**< True when @p codepage is present on the wire. */
    uint8_t codepage[4] = {};
    size_t codepageLen  = 0; /**< Number of valid bytes in @p codepage. */

    bool hasClientId = false; /**< True when @p clientId is present on the wire. */
    uint8_t clientId[16] = {};
    size_t clientIdLen   = 0; /**< Number of valid bytes in @p clientId. */

    uint8_t reqFileId[8] = {};
    size_t reqFileIdLen  = 0; /**< Number of valid bytes in @p reqFileId. */

    uint8_t serverId[16] = {};
    size_t serverIdLen   = 0; /**< Number of valid bytes in @p serverId. */

    bool hasRefTime = false; /**< True when @p refTime is present on the wire. */
    Time refTime;

    bool hasSmlVersion = false; /**< True when @p smlVersion is present on the wire. */
    uint8_t smlVersion = 1; /**< SML version number (default: 1). */

    /**
     * @brief Serialize the List(6) body into @p bs.
     * @param bs Stream to write into.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& bs) const;

    /**
     * @brief Deserialize the List(6) body from @p bs.
     * @param bs Stream to read from.
     * @return 0 on success, negative errno on failure.
     */
    int Deserialize(Kite::ByteStream& bs);
};

} // namespace Sml
