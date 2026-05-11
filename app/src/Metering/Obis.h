/**
 * @file Obis.h
 * @author hoffy98
 * @brief
 * @date 2026-05-11
 */
#pragma once

#include <cerrno>
#include <cstddef>
#include <cstdint>

namespace Metering
{

union Obis
{
    struct Code
    {
        uint8_t A = 0;
        uint8_t B = 0;
        uint8_t C = 0;
        uint8_t D = 0;
        uint8_t E = 0;
        uint8_t F = 0;
    };

    uint8_t bytes[6] = {};
    Code code;
};

union ShortObis
{
    struct ShortCode
    {
        uint8_t C = 0;
        uint8_t D = 0;
        uint8_t E = 0;
    };

    uint8_t bytes[3] = {};
    ShortCode code;
};

/**
 * @brief Extracts the C, D, and E fields of an OBIS code into a @ref ShortObis.
 *
 * @param[in]  obis      Full 6-field OBIS code to shorten.
 * @param[out] shortObis Receives the C, D, and E fields of @p obis.
 */
void ShortenObis(const Obis& obis, ShortObis& shortObis);

/**
 * @brief Looks up the human-readable description for a full OBIS code.
 *
 * Searches the internal OBIS description table for an exact 6-field match.
 *
 * @param[in]  obis       Full 6-field OBIS code to look up.
 * @param[out] outStr     Buffer that receives the null-terminated description string.
 * @param[in]  outStrSize Size of @p outStr in bytes.
 * @return 0 on success, -ENOENT if the OBIS code is not found in the table.
 */
int GetObisDescription(const Obis& obis, char* outStr, size_t outStrSize);

/**
 * @brief Looks up the human-readable description for a short OBIS code (C.D.E).
 *
 * Searches the internal OBIS description table by comparing only the C, D, and E
 * fields. The first matching entry is returned.
 *
 * @param[in]  shortObis  3-field (C, D, E) OBIS code to look up.
 * @param[out] outStr     Buffer that receives the null-terminated description string.
 * @param[in]  outStrSize Size of @p outStr in bytes.
 * @return 0 on success, -ENOENT if no matching entry is found in the table.
 */
int GetObisDescription(const ShortObis& shortObis, char* outStr, size_t outStrSize);

/**
 * @brief Formats a full OBIS code as a null-terminated string (A-B.C.D.E*F).
 *
 * @param[in]  obis       Full 6-field OBIS code to format.
 * @param[out] outStr     Buffer that receives the formatted string.
 * @param[in]  outStrSize Size of @p outStr in bytes.
 * @return The number of characters that would have been written (excluding the
 *         null terminator), as returned by snprintf. A value >= @p outStrSize
 *         indicates truncation.
 */
int GetObisAsString(const Obis& obis, char* outStr, size_t outStrSize);

/**
 * @brief Formats a short OBIS code as a null-terminated string (C.D.E).
 *
 * @param[in]  shortObis  3-field (C, D, E) OBIS code to format.
 * @param[out] outStr     Buffer that receives the formatted string.
 * @param[in]  outStrSize Size of @p outStr in bytes.
 * @return The number of characters that would have been written (excluding the
 *         null terminator), as returned by snprintf. A value >= @p outStrSize
 *         indicates truncation.
 */
int GetObisAsString(const ShortObis& shortObis, char* outStr, size_t outStrSize);

} // namespace Metering