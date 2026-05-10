/**
 * @file GetListReq.h
 * @author hoffy98
 * @brief SML_GetList.Req message body (List(5)).
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstddef>
#include <cstdint>

namespace Sml
{

/**
 * @brief SML_GetList.Req message body — List(5).
 *
 * Wire layout:
 * @code
 *  [OctetString]  clientId            (required)
 *  [OctetString]  serverId  OPTIONAL
 *  [OctetString]  username  OPTIONAL
 *  [OctetString]  password  OPTIONAL
 *  [OctetString]  listName  OPTIONAL  (OBIS code of the desired list)
 * @endcode
 */
struct GetListReq
{
    static constexpr uint32_t kType = 0x00000700; /**< SML message type tag. */

    uint8_t clientId[16] = {};
    size_t  clientIdLen  = 0;     /**< Number of valid bytes in @p clientId. */

    bool    hasServerId  = false; /**< True when @p serverId is present on the wire. */
    uint8_t serverId[16] = {};
    size_t  serverIdLen  = 0;     /**< Number of valid bytes in @p serverId. */

    bool    hasUsername  = false; /**< True when @p username is present on the wire. */
    uint8_t username[32] = {};
    size_t  usernameLen  = 0;     /**< Number of valid bytes in @p username. */

    bool    hasPassword  = false; /**< True when @p password is present on the wire. */
    uint8_t password[32] = {};
    size_t  passwordLen  = 0;     /**< Number of valid bytes in @p password. */

    bool    hasListName  = false; /**< True when @p listName (OBIS code) is present. */
    uint8_t listName[6]  = {};
    size_t  listNameLen  = 0;     /**< Number of valid bytes in @p listName (typically 6). */

    /**
     * @brief Serialize the List(5) body into @p bs.
     * @param bs Stream to write into.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& bs) const;

    /**
     * @brief Deserialize the List(5) body from @p bs.
     * @param bs Stream to read from.
     * @return 0 on success, negative errno on failure.
     */
    int Deserialize(Kite::ByteStream& bs);
};

} // namespace Sml
