/**
 * @file PublicOpenReq.h
 * @author hoffy98
 * @brief SML_PublicOpen.Req message body (List(7)).
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstddef>
#include <cstdint>

namespace Sml
{

/**
 * @brief SML_PublicOpen.Req message body — List(7).
 *
 * Wire layout:
 * @code
 *  [OctetString]  codepage    OPTIONAL  (default: ISO 8859-15)
 *  [OctetString]  clientId              (required, unique client address)
 *  [OctetString]  reqFileId             (required, unique request file ID)
 *  [OctetString]  serverId    OPTIONAL  (absent = broadcast to all devices)
 *  [OctetString]  username    OPTIONAL
 *  [OctetString]  password    OPTIONAL
 *  [Unsigned8]    smlVersion  OPTIONAL  (default: 1)
 * @endcode
 */
struct PublicOpenReq
{
    static constexpr uint32_t kType = 0x00000100; /**< SML message type tag. */

    bool hasCodepage = false; /**< True when @p codepage is present on the wire. */
    uint8_t codepage[4] = {};
    size_t codepageLen  = 0; /**< Number of valid bytes in @p codepage. */

    uint8_t clientId[16] = {};
    size_t clientIdLen   = 0; /**< Number of valid bytes in @p clientId. */

    uint8_t reqFileId[8] = {};
    size_t reqFileIdLen  = 0; /**< Number of valid bytes in @p reqFileId. */

    bool hasServerId = false; /**< True when @p serverId is present (targeted request). */
    uint8_t serverId[16] = {};
    size_t serverIdLen   = 0; /**< Number of valid bytes in @p serverId. */

    bool hasUsername = false; /**< True when @p username is present on the wire. */
    uint8_t username[32] = {};
    size_t usernameLen   = 0; /**< Number of valid bytes in @p username. */

    bool hasPassword = false; /**< True when @p password is present on the wire. */
    uint8_t password[32] = {};
    size_t passwordLen   = 0; /**< Number of valid bytes in @p password. */

    bool hasSmlVersion = false; /**< True when @p smlVersion is present on the wire. */
    uint8_t smlVersion = 1; /**< SML version number (default: 1). */

    /**
     * @brief Serialize the List(7) body into @p bs.
     * @param bs Stream to write into.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& bs) const;

    /**
     * @brief Deserialize the List(7) body from @p bs.
     * @param bs Stream to read from.
     * @return 0 on success, negative errno on failure.
     */
    int Deserialize(Kite::ByteStream& bs);
};

} // namespace Sml
