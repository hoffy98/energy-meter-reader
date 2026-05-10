# SML – Smart Message Language: Binary Protocol Reference

SML is a compact binary protocol for reading and parameterising energy meters. It is designed for low-resource embedded systems. This document covers the binary encoding and transport layer only (no XML).

---

## 1. Layered Structure

```
┌─────────────────────────────────────┐
│  SML Application Layer              │  SML_File → chain of SML_Messages
├─────────────────────────────────────┤
│  SML Binary Encoding                │  TL-Field based TLV encoding
├─────────────────────────────────────┤
│  SML Transport Protocol (v1 or v2)  │  Framing with ESC sequences + CRC16
└─────────────────────────────────────┘
```

---

## 2. Transport Protocol – Version 1 (most common)

Version 1 is a streaming framing protocol. The payload (SML binary data) is wrapped in escape sequences.

### Frame Structure

```
[ESC][START] [SML payload] [padding] [ESC][END+CRC]
```

| Field        | Bytes (hex)   | Description                                                              |
| ------------ | ------------- | ------------------------------------------------------------------------ |
| ESC sequence | `1B 1B 1B 1B` | 4-byte escape marker                                                     |
| START marker | `01 01 01 01` | signals begin of SML file                                                |
| SML payload  | —             | binary-encoded SML messages                                              |
| Padding      | `00` × 0–3    | pads payload to multiple of 4 bytes                                      |
| ESC sequence | `1B 1B 1B 1B` | escape before END                                                        |
| END marker   | `1A XX YY ZZ` | `XX` = number of padding bytes added (0–3); `YY ZZ` = CRC16 (big-endian) |

### ESC in Payload

If the 4-byte ESC sequence `1B 1B 1B 1B` appears in the payload itself, it is escaped by inserting another `1B 1B 1B 1B` immediately after it (sent twice).

### CRC16

- Algorithm: CCITT CRC16 per DIN EN 62056-46
- Covers: all bytes from the very start (first ESC byte) up to and **excluding** the 2 CRC bytes (`YY ZZ`)
- Polynomial: `0x1021`, initial value: `0xFFFF`

### Parsing Steps (receiver)

1. Scan for `1B 1B 1B 1B 01 01 01 01` → start of frame
2. Buffer bytes until `1B 1B 1B 1B 1A XX YY ZZ` is found (de-escape double ESC sequences along the way)
3. Strip `XX` padding bytes from end of payload
4. Verify CRC16
5. Parse the SML payload

---

## 3. Binary Encoding – TL-Field

Every value is preceded by a **Type-Length Field (TL-Field)**. It is usually 1 byte; longer strings need 2+ bytes.

### First TL Byte

| Bits 7–4 | Bits 3–0 | Meaning                                                                     |
| -------- | -------- | --------------------------------------------------------------------------- |
| `0000`   | `LLLL`   | **Octet String**: total length = L bytes (including TL byte itself)         |
| `0100`   | `LLLL`   | **Boolean**: L = 2 (1 TL + 1 data byte)                                     |
| `0101`   | `LLLL`   | **Integer** (signed): L bytes total including TL                            |
| `0110`   | `LLLL`   | **Unsigned**: L bytes total including TL                                    |
| `0111`   | `LLLL`   | **List**: L = number of list elements (TL not counted)                      |
| `1xxx`   | `LLLL`   | More TL bytes follow; shift current L left 4 bits and OR with next byte's L |

> **Length rule for simple types (Octet String, Integer, Unsigned, Boolean):**  
> `L` = total bytes including the TL byte itself → data bytes = `L - 1`
>
> **Length rule for List:**  
> `L` = number of child elements (TL byte not counted)

### Absent OPTIONAL Field

An absent optional field is encoded as a single byte: **`0x01`**  
(= Octet String TL with length 1, which means 0 data bytes – just the TL marker).

### End of SML Message

Encoded as a single byte: **`0x00`**

---

## 4. Primitive Data Type Encodings

| Type                          | TL Byte    | Data Bytes         | Notes                     |
| ----------------------------- | ---------- | ------------------ | ------------------------- |
| `OctetString` (0 bytes)       | `0x01`     | —                  | empty string / absent     |
| `OctetString` (N bytes, N≤14) | `0x0(N+1)` | N bytes            | e.g. 6-byte OBIS: `0x07`  |
| `Boolean`                     | `0x42`     | 1 byte             | `0x00` = false, else true |
| `Integer8`                    | `0x52`     | 1 byte signed      | big-endian                |
| `Integer16`                   | `0x53`     | 2 bytes signed     | big-endian                |
| `Integer32`                   | `0x55`     | 4 bytes signed     | big-endian                |
| `Integer64`                   | `0x59`     | 8 bytes signed     | big-endian                |
| `Unsigned8`                   | `0x62`     | 1 byte             |                           |
| `Unsigned16`                  | `0x63`     | 2 bytes            | big-endian                |
| `Unsigned32`                  | `0x65`     | 4 bytes            | big-endian                |
| `Unsigned64`                  | `0x69`     | 8 bytes            | big-endian                |
| `List` (N elements)           | `0x7N`     | N encoded elements | N ≤ 15 for single TL byte |

> **Leading zero/one compression:** Integers may omit leading zero bytes (unsigned) or leading sign bytes (signed) as long as sign is preserved. Example: value `0x0001` as Unsigned16 may be sent as `0x62 0x01` (Unsigned8).

---

## 5. Compound Type Encoding Rules

### SEQUENCE → encoded as a **List**

A SEQUENCE with N fields is encoded as `List(N)` followed by each field in order:

```
0x7N  [field_1]  [field_2]  ...  [field_N]
```

OPTIONAL absent fields are represented by `0x01` in their position.

### CHOICE → encoded as a **List of 2**

```
0x72  [TAG]  [value]
```

- `TAG` is the type identifier, encoded as:
  - `Unsigned32` for `SML_MessageBody`
  - `Unsigned8` for all other CHOICE types (e.g. `SML_Time`)
- `value` is the encoded content for the chosen variant

> **Note on tag compression:** The `Unsigned32` message type tags for `SML_MessageBody` allow leading-zero byte compression per the TL-Field rules. Many devices transmit the compressed form, e.g. type `0x00000100` sent as `63 01 00` (Unsigned16). Parsers must accept both forms.

### IMPLICIT CHOICE → **no wrapper**

Used for `SML_Value` and `SML_Status`. The TL byte of the actual value directly identifies the type – no List wrapper, no TAG.

---

## 6. SML File Structure

An SML file is a sequence of `SML_Message` structures:

```
SML_Message (PublicOpen.Res or PublicOpen.Req)
SML_Message (data message, e.g. GetList.Res)
...
SML_Message (PublicClose.Res or PublicClose.Req)
```

For **push/meter reading** scenarios (no request), the meter sends a Response file:
`PublicOpen.Res → GetList.Res → PublicClose.Res`

---

## 7. SML_Message (binary layout)

```
SML_Message = List(6):
  0x76
    [OctetString]   transactionId   -- unique ID; echoed in responses
    [Unsigned8]     groupNo         -- 0x00 = no grouping
    [Unsigned8]     abortOnError    -- 0x00=continue, 0x01=skip to next group, 0x02=finish current group then stop, 0xFF=abort immediately
    [List(2)]       messageBody     -- CHOICE: tag + content
      [Unsigned32]    messageType   -- see message type table
      [List(N)]       messageContent
    [Unsigned16]    crc16           -- CRC over bytes from List(6) TL to last byte of messageBody
    0x00                            -- endOfSmlMsg
```

### Message Type Tags

| Tag (hex)     | Message                         |
| ------------- | ------------------------------- |
| `00 00 01 00` | `SML_PublicOpen.Req`            |
| `00 00 01 01` | `SML_PublicOpen.Res`            |
| `00 00 02 00` | `SML_PublicClose.Req`           |
| `00 00 02 01` | `SML_PublicClose.Res`           |
| `00 00 03 00` | `SML_GetProfilePack.Req`        |
| `00 00 03 01` | `SML_GetProfilePack.Res`        |
| `00 00 04 00` | `SML_GetProfileList.Req`        |
| `00 00 04 01` | `SML_GetProfileList.Res`        |
| `00 00 05 00` | `SML_GetProcParameter.Req`      |
| `00 00 05 01` | `SML_GetProcParameter.Res`      |
| `00 00 06 00` | `SML_SetProcParameter.Req`      |
| `00 00 07 00` | `SML_GetList.Req`               |
| `00 00 07 01` | `SML_GetList.Res`               |
| `00 00 08 00` | `SML_GetCosem.Req`              |
| `00 00 08 01` | `SML_GetCosem.Res`              |
| `00 00 09 00` | `SML_SetCosem.Req`              |
| `00 00 09 01` | `SML_SetCosem.Res`              |
| `00 00 0A 00` | `SML_ActionCosem.Req`           |
| `00 00 0A 01` | `SML_ActionCosem.Res`           |
| `00 00 FF 01` | `SML_Attention.Res` (error/ack) |

### Message CRC16

Covers bytes from the **first byte of the `SML_Message` List TL** (`0x76`) up to and **including the last byte of `messageBody`**. The `crc16` and `endOfSmlMsg` bytes are excluded.

---

## 8. Key Message Structures

### SML_PublicOpen.Req — List(7)

```
0x77
  [OctetString]   codepage        OPTIONAL  (default: ISO 8859-15)
  [OctetString]   clientId                  (required, unique client address)
  [OctetString]   reqFileId                 (required, unique request file ID)
  [OctetString]   serverId        OPTIONAL  (absent = broadcast to all devices)
  [OctetString]   username        OPTIONAL
  [OctetString]   password        OPTIONAL
  [Unsigned8]     smlVersion      OPTIONAL  (default: 1)
```

### SML_PublicOpen.Res — List(6)

```
0x76
  [OctetString]   codepage        OPTIONAL  (default: ISO 8859-15)
  [OctetString]   clientId        OPTIONAL
  [OctetString]   reqFileId                 (unique file ID)
  [OctetString]   serverId                  (meter ID)
  [SML_Time]      refTime         OPTIONAL
  [Unsigned8]     smlVersion      OPTIONAL  (default: 1)
```

### SML_PublicClose.Req — List(1)

```
0x71
  [OctetString]   globalSignature OPTIONAL
```

### SML_PublicClose.Res — List(1)

```
0x71
  [OctetString]   globalSignature OPTIONAL
```

### SML_GetList.Req — List(5)

```
0x75
  [OctetString]   clientId
  [OctetString]   serverId        OPTIONAL
  [OctetString]   username        OPTIONAL
  [OctetString]   password        OPTIONAL
  [OctetString]   listName        OPTIONAL  (OBIS code of desired list)
```

### SML_GetList.Res — List(7) _(most important for meter reading)_

```
0x77
  [OctetString]   clientId        OPTIONAL
  [OctetString]   serverId
  [OctetString]   listName        OPTIONAL
  [SML_Time]      actSensorTime   OPTIONAL
  [SML_List]      valList                   (list of SML_ListEntry)
  [OctetString]   listSignature   OPTIONAL
  [SML_Time]      actGatewayTime  OPTIONAL
```

#### SML_List = List(N entries), each entry is SML_ListEntry — List(7)

```
0x77
  [OctetString]   objName                   (OBIS code, typically 6 bytes)
  [SML_Status]    status          OPTIONAL  (IMPLICIT CHOICE: Unsigned8/16/32/64)
  [SML_Time]      valTime         OPTIONAL
  [Unsigned8]     unit            OPTIONAL  (DLMS unit code)
  [Integer8]      scaler          OPTIONAL  (exponent: realValue = value × 10^scaler)
  [SML_Value]     value                     (IMPLICIT CHOICE, type from TL byte)
  [OctetString]   valueSignature  OPTIONAL
```

---

## 9. SML_Time (CHOICE, List(2))

```
0x72
  [Unsigned8]  tag    -- 0x01, 0x02, or 0x03
  [content]
```

| Tag    | Type         | Meaning                                                         |
| ------ | ------------ | --------------------------------------------------------------- |
| `0x01` | `Unsigned32` | `secIndex` – device-internal second counter                     |
| `0x02` | `Unsigned32` | Unix timestamp (seconds since 1970-01-01 00:00:00 UTC)          |
| `0x03` | `List(3)`    | `SML_TimestampLocal` (encoded as `List(3)` = `0x73`, see below) |

`SML_TimestampLocal` binary encoding (content when tag = `0x03`):

```
0x73          -- List(3) = SML_TimestampLocal SEQUENCE
  [Unsigned32]  timestamp        (Unix seconds UTC)
  [Integer16]   localOffset      (offset in minutes, e.g. +60 for CET)
  [Integer16]   seasonTimeOffset (DST offset in minutes, e.g. +60 for CEST)
```

Local time = timestamp + localOffset + seasonTimeOffset (both in minutes).

---

## 10. SML_Value (IMPLICIT CHOICE – no List wrapper)

The TL byte directly identifies the value type:

| TL byte | Type                                          |
| ------- | --------------------------------------------- |
| `0x42`  | Boolean                                       |
| `0x0N`  | OctetString (N−1 bytes of data)               |
| `0x52`  | Integer8                                      |
| `0x53`  | Integer16                                     |
| `0x55`  | Integer32                                     |
| `0x59`  | Integer64                                     |
| `0x62`  | Unsigned8                                     |
| `0x63`  | Unsigned16                                    |
| `0x65`  | Unsigned32                                    |
| `0x69`  | Unsigned64                                    |
| `0x72`  | SML_ListType (CHOICE, e.g. `[0x01]` SML_Time) |

---

## 11. OBIS Codes

OBIS codes identify measurement quantities. Encoded as a 6-byte OctetString:

```
A-B:C.D.E*F
Byte: 0  1  2  3  4  5
```

Common OBIS codes for electricity meters:

| OBIS (hex bytes)    | Meaning                               |
| ------------------- | ------------------------------------- |
| `01 00 01 08 00 FF` | Active energy import (+A), total (Wh) |
| `01 00 02 08 00 FF` | Active energy export (−A), total (Wh) |
| `01 00 10 07 00 FF` | Instantaneous active power total (W)  |
| `01 00 60 01 00 FF` | Meter serial number                   |
| `01 00 60 32 00 02` | Meter manufacturer ID                 |

---

## 12. Parsing a Received SML File (step-by-step)

1. **De-frame**: strip transport protocol, verify CRC16, remove padding
2. **Iterate messages**: loop over `SML_Message` structures until data exhausted
3. **Per message**:
   - Read `List(6)` → `0x76`
   - Read `transactionId` (OctetString)
   - Read `groupNo` (Unsigned8)
   - Read `abortOnError` (Unsigned8)
   - Read message body `List(2)`:
     - Read `Unsigned32` tag → determines message type
     - Read `List(N)` → message-type-specific fields
   - Read `crc16` (Unsigned16) → verify against computed CRC
   - Read `0x00` → endOfSmlMsg
4. **For GetList.Res**: iterate `valList`, for each `SML_ListEntry` extract OBIS code, unit, scaler, and value

---

## 13. Composing a SML_GetList.Req (embedded device example)

To request meter values, build the complete transport frame:

```
Transport header:
  1B 1B 1B 1B   -- ESC
  01 01 01 01   -- START

SML_Message (PublicOpen.Req):
  76            -- List(6)
    [transactionId OctetString]
    62 00        -- groupNo = 0
    62 00        -- abortOnError = 0
    72           -- List(2) = CHOICE SML_MessageBody
      65 00 00 01 00   -- Unsigned32 tag = 0x00000100 (PublicOpen.Req)
      77         -- List(7) = SML_PublicOpen.Req
        01        -- codepage OPTIONAL absent
        [clientId OctetString]
        [reqFileId OctetString]
        01        -- serverId OPTIONAL absent (broadcast) OR [OctetString serverId]
        01        -- username OPTIONAL absent
        01        -- password OPTIONAL absent
        01        -- smlVersion OPTIONAL absent
    [Unsigned16 crc16]
    00           -- endOfSmlMsg

SML_Message (GetList.Req):
  76
    [transactionId OctetString]
    62 00
    62 00
    72
      65 00 00 07 00   -- Unsigned32 tag = 0x00000700 (GetList.Req)
      75         -- List(5) = SML_GetList.Req
        [clientId OctetString]
        01        -- serverId OPTIONAL absent
        01        -- username OPTIONAL absent
        01        -- password OPTIONAL absent
        01        -- listName OPTIONAL absent (device sends its default list)
    [Unsigned16 crc16]
    00

SML_Message (PublicClose.Req):
  76
    [transactionId OctetString]
    62 00
    62 00
    72
      65 00 00 02 00   -- Unsigned32 tag = 0x00000200 (PublicClose.Req)
      71         -- List(1) = SML_PublicClose.Req
        01        -- globalSignature OPTIONAL absent
    [Unsigned16 crc16]
    00

Transport trailer (pad payload to multiple of 4, then):
  1B 1B 1B 1B   -- ESC
  1A XX YY ZZ   -- END: XX=padding count, YY ZZ=CRC16
```

---

## 14. Error Handling (SML_Attention.Res)

When an error occurs, the responder sends `SML_Attention.Res`:

```
List(4):
  [OctetString]   serverId
  [OctetString]   attentionNo    (6-byte error code)
  [OctetString]   attentionMsg   OPTIONAL (human-readable)
  [SML_Tree]      attentionDetails OPTIONAL
```

Common attention codes (hex byte string):

| Code                | Meaning                                                                              |
| ------------------- | ------------------------------------------------------------------------------------ |
| `81 81 C7 C7 FD 00` | OK / positive acknowledgement                                                        |
| `81 81 C7 C7 FD 01` | Request will be executed later; result delivered via push (Response-without-Request) |
| `81 81 C7 C7 FE 00` | Unknown error                                                                        |
| `81 81 C7 C7 FE 01` | Unknown SML message identifier                                                       |
| `81 81 C7 C7 FE 02` | Authentication failed (invalid username/password)                                    |
| `81 81 C7 C7 FE 03` | Target server ID (`serverId`) not available                                          |
| `81 81 C7 C7 FE 04` | Request (`reqFileId`) not available                                                  |
| `81 81 C7 C7 FE 05` | One or more target attribute(s) not writable                                         |
| `81 81 C7 C7 FE 06` | One or more target attribute(s) not readable                                         |
| `81 81 C7 C7 FE 07` | Communication with measurement point disturbed                                       |
| `81 81 C7 C7 FE 08` | Raw data not interpretable                                                           |
| `81 81 C7 C7 FE 09` | Delivered value outside valid range                                                  |
| `81 81 C7 C7 FE 0A` | Request not executed (e.g. `parameterTreePath` points to non-existent element)       |
| `81 81 C7 C7 FE 0B` | CRC error                                                                            |
| `81 81 C7 C7 FE 0C` | Broadcast not supported                                                              |
| `81 81 C7 C7 FE 0D` | Unexpected SML message (e.g. file without `Open.Req`)                                |
| `81 81 C7 C7 FE 0E` | Unknown object in profile (OBIS code not recorded in requested profile)              |
| `81 81 C7 C7 FE 0F` | Unsupported data type in set command                                                 |
| `81 81 C7 C7 FE 10` | Optional element not supported                                                       |
| `81 81 C7 C7 FE 11` | Requested profile has no entries                                                     |
| `81 81 C7 C7 FE 12` | Profile request: end boundary is before start boundary                               |
| `81 81 C7 C7 FE 13` | Profile request: no entries in requested range (entries exist outside the range)     |
| `81 81 C7 C7 FE 14` | SML file terminated without `SML_Close`                                              |
| `81 81 C7 C7 FE 15` | Profile temporarily unavailable (e.g. being reorganised or signature being computed) |
