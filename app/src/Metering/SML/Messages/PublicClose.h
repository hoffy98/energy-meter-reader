/**
 * @file PublicClose.h
 * @author hoffy98
 * @brief SML_PublicClose.Req and SML_PublicClose.Res message bodies (both List(1)).
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstddef>
#include <cstdint>

namespace Sml
{

/**
 * @brief SML_PublicClose.Req message body — List(1).
 *
 * Wire layout:
 * @code
 *  [OctetString]  globalSignature  OPTIONAL
 * @endcode
 */
struct PublicCloseReq
{
    static constexpr uint32_t kType = 0x00000200; /**< SML message type tag. */

    bool hasSignature = false; /**< True when @p signature is present on the wire. */
    uint8_t signature[32] = {};
    size_t signatureLen   = 0; /**< Number of valid bytes in @p signature. */

    /**
     * @brief Serialize the List(1) body into @p bs.
     * @param bs Stream to write into.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& bs) const;

    /**
     * @brief Deserialize the List(1) body from @p bs.
     * @param bs Stream to read from.
     * @return 0 on success, negative errno on failure.
     */
    int Deserialize(Kite::ByteStream& bs);
};

/**
 * @brief SML_PublicClose.Res message body — List(1).
 *
 * Wire layout:
 * @code
 *  [OctetString]  globalSignature  OPTIONAL
 * @endcode
 */
struct PublicCloseRes
{
    static constexpr uint32_t kType = 0x00000201; /**< SML message type tag. */

    bool hasSignature = false; /**< True when @p signature is present on the wire. */
    uint8_t signature[32] = {};
    size_t signatureLen   = 0; /**< Number of valid bytes in @p signature. */

    /**
     * @brief Serialize the List(1) body into @p bs.
     * @param bs Stream to write into.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& bs) const;

    /**
     * @brief Deserialize the List(1) body from @p bs.
     * @param bs Stream to read from.
     * @return 0 on success, negative errno on failure.
     */
    int Deserialize(Kite::ByteStream& bs);
};

} // namespace Sml
