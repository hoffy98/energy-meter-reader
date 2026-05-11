/**
 * @file Transport.cpp
 * @author hoffy98
 * @brief SML Version 1 transport layer: ESC-sequence framing and CRC16 verification.
 * @date 2026-05-10
 */
#include "Transport.h"

#include <zephyr/logging/log.h>

#include "Crc.h"

LOG_MODULE_REGISTER(sml_transport, CONFIG_SML_LOG_LEVEL);

namespace Sml
{

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------

static constexpr uint8_t kEsc[4]   = { 0x1B, 0x1B, 0x1B, 0x1B };
static constexpr uint8_t kStart[4] = { 0x01, 0x01, 0x01, 0x01 };
static constexpr uint8_t kEnd      = 0x1A;

// ---------------------------------------------------------------------------
// Encode
// ---------------------------------------------------------------------------

int Transport::Encode(const Kite::ByteStream& payload, Kite::ByteStream& out) const
{
    const uint8_t* data = payload.GetData();
    size_t dataLen      = payload.GetWritePos();

    // Compute padding so that (dataLen + padCount) % 4 == 0.
    uint8_t padCount = static_cast<uint8_t>((4 - (dataLen % 4)) % 4);

    // Upper-bound space check:
    // header(8) + payload(worst-case doubled: 2*dataLen) + padding(3)
    // + ESC(4) + END(1) + padCount(1) + CRC(2) = 8 + 2*dataLen + 11
    // We do a conservative check; the write calls below return -ENOSPC.

    // --- Header: ESC + START ---
    for (uint8_t b : kEsc)
    {
        if (out.Write(b) < 0)
        {
            return -ENOSPC;
        }
    }
    for (uint8_t b : kStart)
    {
        if (out.Write(b) < 0)
        {
            return -ENOSPC;
        }
    }

    // --- Payload with ESC escaping ---
    // Scan for 4-byte ESC sequence and double it.
    size_t i = 0;
    while (i < dataLen)
    {
        // Check if a 4-byte ESC sequence starts at position i.
        if ((i + 4 <= dataLen) && data[i] == 0x1B && data[i + 1] == 0x1B &&
            data[i + 2] == 0x1B && data[i + 3] == 0x1B)
        {
            // Write original ESC ...
            for (int k = 0; k < 4; ++k)
            {
                if (out.Write(0x1B) < 0)
                {
                    return -ENOSPC;
                }
            }
            // ... then the escaping copy.
            for (int k = 0; k < 4; ++k)
            {
                if (out.Write(0x1B) < 0)
                {
                    return -ENOSPC;
                }
            }
            i += 4;
        }
        else
        {
            if (out.Write(data[i]) < 0)
            {
                return -ENOSPC;
            }
            ++i;
        }
    }

    // --- Padding ---
    for (uint8_t p = 0; p < padCount; ++p)
    {
        if (out.Write(static_cast<uint8_t>(0x00)) < 0)
        {
            return -ENOSPC;
        }
    }

    // --- ESC + END header (without CRC bytes) ---
    for (uint8_t b : kEsc)
    {
        if (out.Write(b) < 0)
        {
            return -ENOSPC;
        }
    }
    if (out.Write(kEnd) < 0)
    {
        return -ENOSPC;
    }
    if (out.Write(padCount) < 0)
    {
        return -ENOSPC;
    }

    // CRC16 covers all bytes written so far (start of frame through padCount byte).
    // CRC-16/IBM-SDLC: poly=0x1021, init=0xFFFF, refin=true, refout=true, xorout=0xFFFF
    size_t frameLen = out.GetWritePos();
    uint16_t crc    = Sml::Crc(out.GetData(), frameLen);

    // Write CRC big-endian.
    if (out.Write(static_cast<uint8_t>(crc >> 8)) < 0)
    {
        return -ENOSPC;
    }
    if (out.Write(static_cast<uint8_t>(crc & 0xFF)) < 0)
    {
        return -ENOSPC;
    }

    return 0;
}

// ---------------------------------------------------------------------------
// Decode
// ---------------------------------------------------------------------------

int Transport::Decode(Kite::ByteStream& in, Kite::ByteStream& payload) const
{
    const uint8_t* buf = in.GetData();
    size_t bufLen      = in.GetWritePos(); // total bytes available in stream

    // -----------------------------------------------------------------------
    // Step 1: locate start marker  1B 1B 1B 1B  01 01 01 01
    // -----------------------------------------------------------------------
    size_t startIdx = SIZE_MAX;
    if (bufLen >= 8)
    {
        for (size_t s = 0; s <= bufLen - 8; ++s)
        {
            if (buf[s] == 0x1B && buf[s + 1] == 0x1B && buf[s + 2] == 0x1B &&
                buf[s + 3] == 0x1B && buf[s + 4] == 0x01 &&
                buf[s + 5] == 0x01 && buf[s + 6] == 0x01 && buf[s + 7] == 0x01)
            {
                startIdx = s;
                break;
            }
        }
    }
    if (startIdx == SIZE_MAX)
    {
        LOG_DBG("Transport::Decode: no start marker found");
        return -ENODATA;
    }

    // -----------------------------------------------------------------------
    // Step 2: scan for end marker  1B 1B 1B 1B  1A  after the start marker.
    // The end sequence is  1B 1B 1B 1B 1A XX YY ZZ  (8 bytes total).
    // Double-ESC sequences inside the payload must not be mistaken for the
    // end marker, so we walk the payload de-escaping as we go.
    // -----------------------------------------------------------------------
    size_t payloadStart = startIdx + 8; // first byte after the START marker
    size_t endEscIdx    = SIZE_MAX; // index of the 0x1B that opens the END ESC

    size_t j = payloadStart;
    while (j + 4 <= bufLen)
    {
        if (buf[j] == 0x1B && buf[j + 1] == 0x1B && buf[j + 2] == 0x1B && buf[j + 3] == 0x1B)
        {
            // Could be either a doubled ESC (escaped literal) or the END ESC.
            if (j + 8 <= bufLen && buf[j + 4] == 0x1B && buf[j + 5] == 0x1B &&
                buf[j + 6] == 0x1B && buf[j + 7] == 0x1B)
            {
                // Doubled ESC — skip all 8 bytes.
                j += 8;
            }
            else
            {
                // Not doubled — this must be the END ESC.
                endEscIdx = j;
                break;
            }
        }
        else
        {
            ++j;
        }
    }

    if (endEscIdx == SIZE_MAX)
    {
        LOG_DBG("Transport::Decode: no end marker found");
        return -ENODATA;
    }

    // We need at least 8 more bytes:  1B 1B 1B 1B  1A  XX  YY  ZZ
    if (endEscIdx + 8 > bufLen)
    {
        LOG_DBG("Transport::Decode: incomplete end sequence");
        return -ENODATA;
    }
    if (buf[endEscIdx + 4] != kEnd)
    {
        LOG_WRN("Transport::Decode: end marker byte not 0x1A");
        return -EBADMSG;
    }

    uint8_t padCount  = buf[endEscIdx + 5];
    uint16_t wireHigh = buf[endEscIdx + 6];
    uint16_t wireLow  = buf[endEscIdx + 7];
    uint16_t wireCrc  = static_cast<uint16_t>((wireHigh << 8) | wireLow);

    // Total frame length for CRC covers from startIdx through (endEscIdx + 5)
    // inclusive, i.e. the padCount byte — excluding the 2 CRC bytes.
    size_t crcLen = (endEscIdx + 6) - startIdx; // bytes from start ESC up to (not incl.) YY
    uint16_t computedCrc = Sml::Crc(buf + startIdx, crcLen);

    if (computedCrc != wireCrc)
    {
        LOG_WRN("Transport::Decode: CRC mismatch (expected 0x%04x, got 0x%04x)",
                computedCrc, wireCrc);
        return -EBADMSG;
    }

    // -----------------------------------------------------------------------
    // Step 3: de-escape and write payload bytes into `payload`.
    // The raw payload spans [payloadStart, endEscIdx), then strip padCount bytes.
    // -----------------------------------------------------------------------
    size_t rawLen = endEscIdx - payloadStart;
    if (padCount > rawLen)
    {
        LOG_WRN("Transport::Decode: padCount %u > rawLen %u", padCount,
                static_cast<unsigned>(rawLen));
        return -EBADMSG;
    }
    size_t payloadRawEnd = endEscIdx - padCount; // last byte of actual payload + 1

    size_t k = payloadStart;
    while (k < payloadRawEnd)
    {
        if ((k + 8 <= payloadRawEnd) && buf[k] == 0x1B && buf[k + 1] == 0x1B &&
            buf[k + 2] == 0x1B && buf[k + 3] == 0x1B && buf[k + 4] == 0x1B &&
            buf[k + 5] == 0x1B && buf[k + 6] == 0x1B && buf[k + 7] == 0x1B)
        {
            // Doubled ESC — emit single ESC sequence.
            for (int e = 0; e < 4; ++e)
            {
                if (payload.Write(0x1B) < 0)
                {
                    return -ENOSPC;
                }
            }
            k += 8;
        }
        else
        {
            if (payload.Write(buf[k]) < 0)
            {
                return -ENOSPC;
            }
            ++k;
        }
    }

    // Advance the input stream read cursor past the consumed frame.
    in.SeekRead(endEscIdx + 8);

    return 0;
}

} // namespace Sml