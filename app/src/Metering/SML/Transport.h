/**
 * @file Transport.h
 * @author hoffy98
 * @brief SML Version 1 transport layer: ESC-sequence framing and CRC16 verification.
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

namespace Sml
{

/**
 * @brief SML Version 1 transport layer: ESC-sequence framing and transport CRC16.
 *
 * Operates independently of the message layer. The typical data flow is:
 * @code
 *   Tx: Serializer → Transport::Encode → UART/RS-485
 *   Rx: UART/RS-485   → Transport::Decode → Parser
 * @endcode
 *
 * Frame structure (transport v1):
 * @code
 *   [1B 1B 1B 1B] [01 01 01 01]   – ESC + START marker
 *   [SML payload]                  – raw message bytes
 *   [00 x 0-3]                     – padding to next 4-byte boundary
 *   [1B 1B 1B 1B] [1A XX YY ZZ]   – ESC + END (XX = pad count, YY:ZZ = CRC16)
 * @endcode
 *
 * ESC escaping: any literal @c 1B 1B 1B 1B sequence inside the payload is
 * doubled (@c 1B 1B 1B 1B 1B 1B 1B 1B) on encode and collapsed on decode.
 *
 * CRC16: CCITT (polynomial 0x1021, initial value 0xFFFF) covering all bytes
 * from the first ESC byte up to and excluding the two CRC bytes (YY ZZ).
 */
class Transport
{
public:
    /**
     * @brief Wrap @p payload in an ESC frame and append the result to @p out.
     * @param payload Raw SML message bytes (no framing); read from start to written extent.
     * @param out     Destination ByteStream; receives the complete framed octet sequence.
     * @return 0 on success, -ENOSPC if @p out has insufficient free space.
     */
    int Encode(const Kite::ByteStream& payload, Kite::ByteStream& out) const;

    /**
     * @brief Scan @p in for the next valid ESC frame, decode it, and write the
     *        raw SML payload into @p payload.
     *
     * Double-ESC sequences inside the payload are collapsed. Padding bytes are
     * stripped. The transport CRC16 is verified before the payload is accepted.
     * The read cursor of @p in is advanced past the consumed frame on success.
     * @param in      Input ByteStream containing one or more framed octets.
     * @param payload Destination ByteStream; receives the de-framed SML payload bytes.
     * @return 0 on success.
     * @return -ENODATA if no complete frame is found in @p in.
     * @return -EBADMSG on transport CRC16 mismatch.
     * @return -ENOSPC  if @p payload has insufficient free space.
     */
    int Decode(Kite::ByteStream& in, Kite::ByteStream& payload) const;
};

} // namespace Sml
