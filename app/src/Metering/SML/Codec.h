/**
 * @file Codec.h
 * @author hoffy98
 * @brief Low-level stateless TL-field encode / decode helpers for the SML binary protocol.
 * @date 2026-05-10
 */
#pragma once

#include <Kite/ByteStream.h>

#include <cstddef>
#include <cstdint>

namespace Sml
{

/**
 * @brief SML TL-field type nibble values (bits 6–4 of the first TL byte).
 */
enum class Type : uint8_t
{
    OctetString = 0x00,
    Boolean     = 0x04,
    Integer     = 0x05,
    Unsigned    = 0x06,
    List        = 0x07,
};

/**
 * @brief Low-level stateless helpers for reading and writing SML TL-fields.
 *
 * All methods operate directly on a Kite::ByteStream configured for Big-endian
 * byte order. Every method returns 0 on success and a negative errno value on
 * failure, matching the ByteStream convention.
 */
class Codec
{
public:
    // -------------------------------------------------------------------------
    // Decode
    // -------------------------------------------------------------------------

    /**
     * @brief Read one (or more) TL bytes and return the element type and data byte count.
     *
     * Multi-byte TL fields (encoded length > 14) are handled transparently.
     * @param bs      Stream to read from.
     * @param type    Receives the type nibble of the TL field.
     * @param dataLen Receives the number of data bytes that follow the TL field.
     * @return 0 on success, -ENODATA if the stream has insufficient data.
     */
    static int ReadTL(Kite::ByteStream& bs, Type& type, size_t& dataLen);

    /**
     * @brief Consume the "absent" optional marker (0x01) if present.
     *
     * If the next byte is 0x01 it is consumed and @p absent is set to true.
     * Otherwise the stream is left untouched and @p absent is set to false.
     * @param bs     Stream to inspect.
     * @param absent Set to true when the absent marker was found and consumed.
     * @return 0 on success, -ENODATA if the stream is empty.
     */
    static int ReadAbsent(Kite::ByteStream& bs, bool& absent);

    /**
     * @brief Read an OctetString TL field and its data bytes into @p buf.
     * @param bs     Stream to read from.
     * @param buf    Destination buffer.
     * @param bufCap Capacity of @p buf in bytes; must be large enough for the data.
     * @param len    Receives the actual number of data bytes read.
     * @return 0 on success, -ENODATA if insufficient data, -ENOSPC if @p bufCap is too small.
     */
    static int ReadOctetString(Kite::ByteStream& bs, uint8_t* buf, size_t bufCap, size_t& len);

    /**
     * @brief Read a List TL field and return the number of child elements.
     * @param bs    Stream to read from.
     * @param count Receives the number of elements in the list.
     * @return 0 on success, -ENODATA if insufficient data, -EINVAL if the TL is not a List.
     */
    static int ReadListHeader(Kite::ByteStream& bs, size_t& count);

    /**
     * @brief Read an Unsigned value of 1, 2, 4, or 8 data bytes.
     * @param bs      Stream to read from.
     * @param value   Receives the value widened to uint64_t.
     * @param dataLen Receives the number of data bytes actually read (after the TL byte).
     * @return 0 on success, -ENODATA if insufficient data.
     */
    static int ReadUnsigned(Kite::ByteStream& bs, uint64_t& value, size_t& dataLen);

    /**
     * @brief Read a signed Integer value of 1, 2, 4, or 8 data bytes.
     * @param bs      Stream to read from.
     * @param value   Receives the value widened to int64_t.
     * @param dataLen Receives the number of data bytes actually read (after the TL byte).
     * @return 0 on success, -ENODATA if insufficient data.
     */
    static int ReadInteger(Kite::ByteStream& bs, int64_t& value, size_t& dataLen);

    /**
     * @brief Read a Boolean TL field followed by one data byte.
     * @param bs    Stream to read from.
     * @param value Receives the decoded boolean (non-zero byte → true).
     * @return 0 on success, -ENODATA if insufficient data.
     */
    static int ReadBoolean(Kite::ByteStream& bs, bool& value);

    // -------------------------------------------------------------------------
    // Encode
    // -------------------------------------------------------------------------

    /**
     * @brief Write the absent optional marker (0x01) into @p bs.
     * @param bs Stream to write into.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteAbsent(Kite::ByteStream& bs);

    /**
     * @brief Write the end-of-SML-message marker (0x00) into @p bs.
     * @param bs Stream to write into.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteEndOfMessage(Kite::ByteStream& bs);

    /**
     * @brief Write a List TL byte encoding @p count child elements.
     * @param bs    Stream to write into.
     * @param count Number of child elements; must be ≤ 15 for a single-byte TL field.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteListHeader(Kite::ByteStream& bs, uint8_t count);

    /**
     * @brief Write an OctetString TL field followed by @p len data bytes from @p data.
     * @param bs   Stream to write into.
     * @param data Pointer to the data bytes.
     * @param len  Number of data bytes to write.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteOctetString(Kite::ByteStream& bs, const uint8_t* data, size_t len);

    /**
     * @brief Write a Boolean TL field and its one-byte value into @p bs.
     * @param bs    Stream to write into.
     * @param value The boolean value to encode.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteBoolean(Kite::ByteStream& bs, bool value);

    /**
     * @brief Write an Unsigned8 TL field and its value into @p bs.
     * @param bs    Stream to write into.
     * @param value The value to encode.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteUnsigned8(Kite::ByteStream& bs, uint8_t value);

    /**
     * @brief Write an Unsigned16 TL field and its big-endian value into @p bs.
     * @param bs    Stream to write into.
     * @param value The value to encode.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteUnsigned16(Kite::ByteStream& bs, uint16_t value);

    /**
     * @brief Write an Unsigned32 TL field and its big-endian value into @p bs.
     * @param bs    Stream to write into.
     * @param value The value to encode.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteUnsigned32(Kite::ByteStream& bs, uint32_t value);

    /**
     * @brief Write an Unsigned64 TL field and its big-endian value into @p bs.
     * @param bs    Stream to write into.
     * @param value The value to encode.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteUnsigned64(Kite::ByteStream& bs, uint64_t value);

    /**
     * @brief Write an Integer8 TL field and its value into @p bs.
     * @param bs    Stream to write into.
     * @param value The value to encode.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteInteger8(Kite::ByteStream& bs, int8_t value);

    /**
     * @brief Write an Integer16 TL field and its big-endian value into @p bs.
     * @param bs    Stream to write into.
     * @param value The value to encode.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteInteger16(Kite::ByteStream& bs, int16_t value);

    /**
     * @brief Write an Integer32 TL field and its big-endian value into @p bs.
     * @param bs    Stream to write into.
     * @param value The value to encode.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteInteger32(Kite::ByteStream& bs, int32_t value);

    /**
     * @brief Write an Integer64 TL field and its big-endian value into @p bs.
     * @param bs    Stream to write into.
     * @param value The value to encode.
     * @return 0 on success, -ENOSPC if insufficient space.
     */
    static int WriteInteger64(Kite::ByteStream& bs, int64_t value);
};

} // namespace Sml
