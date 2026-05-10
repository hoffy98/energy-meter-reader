/**
 * @file Status.h
 * @author hoffy98
 * @brief SML_Status IMPLICIT CHOICE type (Unsigned8 / 16 / 32 / 64 or absent).
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstdint>

#include "../Codec.h"

namespace Sml
{

/**
 * @brief Represents the SML_Status IMPLICIT CHOICE (Unsigned8 / 16 / 32 / 64).
 *
 * The TL byte of the actual value directly identifies the integer width; there
 * is no surrounding List wrapper. When the field is absent on the wire,
 * @p present is false and @p value is 0.
 */
struct Status
{
    bool present = false;
    uint64_t value = 0; /**< Status bits, widened to 64-bit regardless of the wire width. */

    /**
     * @brief Serialize into @p bs.
     *
     * Writes the absent marker (0x01) when @p present is false; otherwise
     * encodes @p value using the smallest fitting Unsigned TL type.
     * @param bs Stream to write into.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& bs) const;

    /**
     * @brief Deserialize from @p bs.
     *
     * Accepts Unsigned8 / 16 / 32 / 64 or the absent marker (0x01).
     * @param bs Stream to read from.
     * @return 0 on success, negative errno on failure.
     */
    int Deserialize(Kite::ByteStream& bs);
};

} // namespace Sml
