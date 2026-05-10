/**
 * @file ListEntry.h
 * @author hoffy98
 * @brief One entry in the SML_List carried by SML_GetList.Res (List(7)).
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstddef>
#include <cstdint>

#include "Status.h"
#include "Time.h"
#include "Value.h"

namespace Sml
{

/**
 * @brief One entry in the SML_List carried by SML_GetList.Res, encoded as List(7).
 *
 * Wire layout:
 * @code
 *  [OctetString]  objName          – OBIS code (typically 6 bytes)
 *  [SML_Status]   status   OPTIONAL – IMPLICIT CHOICE (Unsigned8/16/32/64)
 *  [SML_Time]     valTime  OPTIONAL – measurement timestamp
 *  [Unsigned8]    unit     OPTIONAL – DLMS unit code
 *  [Integer8]     scaler   OPTIONAL – exponent: realValue = rawValue x 10^scaler
 *  [SML_Value]    value            – IMPLICIT CHOICE
 *  [OctetString]  valueSignature   OPTIONAL
 * @endcode
 */
struct ListEntry
{
    // --- objName (OBIS code) ---
    uint8_t objName[6] = {};
    size_t objNameLen = 0; /**< Number of valid bytes in @p objName (typically 6). */

    // --- status (OPTIONAL IMPLICIT CHOICE) ---
    Status status;

    // --- valTime (OPTIONAL) ---
    bool hasValTime = false; /**< True when @p valTime carries a valid timestamp. */
    Time valTime;

    // --- unit (OPTIONAL) ---
    bool hasUnit = false; /**< True when @p unit is present on the wire. */
    uint8_t unit = 0;     /**< DLMS unit code (e.g. 27 = W, 30 = Wh). */

    // --- scaler (OPTIONAL) ---
    bool hasScaler = false; /**< True when @p scaler is present on the wire. */
    int8_t scaler = 0; /**< Base-10 exponent: realValue = rawValue x 10^scaler. */

    // --- value (IMPLICIT CHOICE) ---
    Value value;

    // --- valueSignature (OPTIONAL) ---
    bool hasValueSignature = false; /**< True when a value signature is present. */
    uint8_t valueSignature[32] = {};
    size_t valueSignatureLen = 0; /**< Number of valid bytes in @p valueSignature. */

    /**
     * @brief Serialize this entry as List(7) into @p bs.
     * @param bs Stream to write into.
     * @return 0 on success, negative errno on failure.
     */
    int Serialize(Kite::ByteStream& bs) const;

    /**
     * @brief Deserialize a List(7) entry from @p bs.
     * @param bs Stream to read from.
     * @return 0 on success, negative errno on failure.
     */
    int Deserialize(Kite::ByteStream& bs);
};

} // namespace Sml
