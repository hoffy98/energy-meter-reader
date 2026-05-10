# SML Implementation Reference

Implementation of the SML (Smart Message Language) binary protocol for Zephyr OS embedded targets (ESP32-S3). All code lives under `app/src/Metering/SML/` in the `Sml` namespace. No heap allocation; all state is stack-local or caller-supplied.

---

## Architecture

```
┌──────────────────────────────────────────────────────┐
│  Application code                                    │
│  (fills structs, reads ListEntry fields)             │
├──────────────────────────────────────────────────────┤
│  Serializer          │  Parser                       │
│  Builds SML payloads │  Decodes SML payloads         │
├──────────────────────────────────────────────────────┤
│  Message             │  (Message, GetListRes, …)     │
│  Per-message CRC16   │  Struct types                 │
├──────────────────────┴───────────────────────────────┤
│  Codec                                               │
│  Primitive TL-field read/write helpers               │
├──────────────────────────────────────────────────────┤
│  Transport                                           │
│  ESC framing + transport CRC16                       │
└──────────────────────────────────────────────────────┘
          ▲ Kite::ByteStream used at every layer
```

**Data flow — receive:**

```
UART bytes → Transport::Decode → Parser::Parse → callbacks
```

**Data flow — transmit:**

```
Fill structs → Serializer::BuildGetListRequest → Transport::Encode → UART bytes
```

---

## Classes and Types

### `Transport`

Handles SML Transport Protocol v1 framing. Stateless; both methods are `const`.

| Method                 | Description                                                                                                                                                                                                                                                                                 |
| ---------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `Encode(payload, out)` | Wraps a raw SML payload in `1B 1B 1B 1B 01 01 01 01 … 1B 1B 1B 1B 1A XX YY ZZ`. Doubles any literal ESC sequence in the payload. Pads to a 4-byte boundary. Computes and appends CRC16. Returns `-ENOSPC` if `out` runs out of space.                                                       |
| `Decode(in, payload)`  | Scans `in` for a complete ESC frame. Verifies transport CRC16. Collapses doubled ESC sequences. Strips padding. Writes the raw SML payload to `payload`. Advances `in`'s read cursor past the consumed frame. Returns `-ENODATA` (no frame found), `-EBADMSG` (CRC mismatch), or `-ENOSPC`. |

### `Parser` + `ParserCallbacks`

Callback-driven; no message array is built. Operates on an already de-framed `ByteStream`. Verifies per-message CRC16 before invoking any callback.

```cpp
struct ParserCallbacks {
    int (*onPublicOpenReq) (const PublicOpenReq&,  void* ctx);
    int (*onPublicOpenRes) (const PublicOpenRes&,  void* ctx);
    int (*onPublicCloseReq)(const PublicCloseReq&, void* ctx);
    int (*onPublicCloseRes)(const PublicCloseRes&, void* ctx);
    int (*onGetListReq)    (const GetListReq&,     void* ctx);
    int (*onGetListRes)    (const GetListRes&,     void* ctx); // header fields only
    int (*onListEntry)     (const ListEntry&,      void* ctx); // once per valList entry
    void* ctx;
};
```

Any callback left `nullptr` silently skips that message type. Returning a non-zero value from a callback aborts parsing with that code.

`Parser::Parse(bs, cbs)` iterates until the stream is exhausted or an error occurs. Unknown message types are skipped (CRC consumed, `LOG_DBG` emitted).

### `Serializer`

| Method                                                           | Description                                                                                                  |
| ---------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------ |
| `BuildGetListRequest(payload, openReq, getListReq, closeReq)`    | Convenience: serializes PublicOpen.Req → GetList.Req → PublicClose.Req in one call.                          |
| `Serialize(payload, messages, count)`                            | Serializes an arbitrary array of `Message` structs (not supported for `GetListRes`).                         |
| `SerializeGetListRes(payload, envelope, header, nextEntry, ctx)` | Serializes a `GetList.Res` message with a variable-length valList supplied via the `EntryProvider` callback. |

### `Message`

`struct Message` is the full `SML_Message` List(6) envelope. It holds `transactionId`, `groupNo`, `abortOnError`, the `MessageType` discriminator, and a `MessageBody` union. `Serialize` and `Deserialize` compute / verify the per-message CRC16.

`GetListRes` is excluded from `MessageBody` because its variable-length `valList` requires callback-based I/O; use `Parser` / `Serializer::SerializeGetListRes` instead.

### Message body structs

| Struct                              | Wire layout | Notable fields                                                                                                        |
| ----------------------------------- | ----------- | --------------------------------------------------------------------------------------------------------------------- |
| `PublicOpenReq`                     | `List(7)`   | `clientId`, `reqFileId`; optional `codepage`, `serverId`, `username`, `password`, `smlVersion`                        |
| `PublicOpenRes`                     | `List(6)`   | `reqFileId`, `serverId`; optional `clientId`, `refTime` (`Time`), `smlVersion`                                        |
| `PublicCloseReq` / `PublicCloseRes` | `List(1)`   | optional `globalSignature`                                                                                            |
| `GetListReq`                        | `List(5)`   | `clientId`; optional `serverId`, `username`, `password`, `listName`                                                   |
| `GetListRes`                        | `List(7)`   | `serverId`; optional `clientId`, `listName`, `actSensorTime`, `listSignature`, `actGatewayTime`; valList via callback |

### `ListEntry`

One element of a `GetList.Res` valList. `List(7)` on the wire.

```cpp
struct ListEntry {
    uint8_t  objName[6];   size_t objNameLen;   // OBIS code
    Status   status;                             // optional IMPLICIT CHOICE
    bool     hasValTime;   Time   valTime;       // optional timestamp
    bool     hasUnit;      uint8_t unit;         // DLMS unit code
    bool     hasScaler;    int8_t  scaler;       // base-10 exponent
    Value    value;                              // IMPLICIT CHOICE
    bool     hasValueSignature;
    uint8_t  valueSignature[32]; size_t valueSignatureLen;
};
```

`realValue = value.u32 * pow(10, scaler)` (adjust type to match `value.type`).

### `Value`

`SML_Value` IMPLICIT CHOICE. `value.type` (a `ValueType` enum) selects the active union member:

| `ValueType`      | Field                | Notes                                                                            |
| ---------------- | -------------------- | -------------------------------------------------------------------------------- |
| `Absent`         | —                    | encoded as `0x01`                                                                |
| `OctetString`    | `strData` / `strLen` | zero-copy pointer into source `ByteStream`; valid only while the buffer is alive |
| `Boolean`        | `boolean`            |                                                                                  |
| `Int8/16/32/64`  | `i8/i16/i32/i64`     |                                                                                  |
| `Uint8/16/32/64` | `u8/u16/u32/u64`     |                                                                                  |

---

## Example: Deserializing a meter push frame (receive path)

A meter periodically pushes `PublicOpen.Res → GetList.Res → PublicClose.Res` without a prior request.

```cpp
#include "Metering/SML/Parser.h"
#include "Metering/SML/Transport.h"
#include <Kite/ByteStream.h>

// Buffers — size to your largest expected frame / payload.
static uint8_t rxBuf[512];
static uint8_t smlBuf[400];

// Called from UART receive handler with the raw bytes from the wire.
void OnUartData(const uint8_t* data, size_t len)
{
    // 1. Wrap the incoming bytes in a read-only ByteStream.
    Kite::ByteStream in(rxBuf, sizeof(rxBuf));
    // (Assume rxBuf was filled externally; set the write cursor.)
    // in.SeekWrite(len);   // or however your ByteStream is populated

    // 2. De-frame: Transport strips ESC, verifies transport CRC16, removes padding.
    Kite::ByteStream payload(smlBuf, sizeof(smlBuf));
    Sml::Transport transport;
    int rc = transport.Decode(in, payload);
    if (rc == -ENODATA) { return; }              // incomplete frame — wait for more bytes
    if (rc == -EBADMSG) { /* transport CRC error */ return; }
    if (rc < 0)         { /* other error */         return; }

    // 3. Set up callbacks.
    struct Ctx {
        const char* serverIdStr; // populated from onPublicOpenRes
    };
    Ctx ctx{};

    Sml::ParserCallbacks cbs{};
    cbs.ctx = &ctx;

    cbs.onPublicOpenRes = [](const Sml::PublicOpenRes& msg, void* c) -> int {
        // Extract server ID (meter serial number).
        auto* ctx = static_cast<Ctx*>(c);
        (void)ctx;
        // msg.serverId[0..msg.serverIdLen-1] contains the meter ID bytes.
        return 0;
    };

    cbs.onGetListRes = [](const Sml::GetListRes& res, void* c) -> int {
        // Called once with the header fields (serverId, timestamps, …).
        // Individual list entries arrive via onListEntry.
        (void)res; (void)c;
        return 0;
    };

    cbs.onListEntry = [](const Sml::ListEntry& entry, void* c) -> int {
        (void)c;

        // Check OBIS code (example: active energy import 01 00 01 08 00 FF).
        static constexpr uint8_t kActiveImport[6] = {0x01,0x00,0x01,0x08,0x00,0xFF};
        if (entry.objNameLen == 6 &&
            memcmp(entry.objName, kActiveImport, 6) == 0)
        {
            if (entry.value.type == Sml::ValueType::Uint32) {
                int8_t  scaler = entry.hasScaler ? entry.scaler : 0;
                uint8_t unit   = entry.hasUnit   ? entry.unit   : 0;
                // realValue = entry.value.u32 * 10^scaler  (unit 30 = Wh)
                (void)scaler; (void)unit;
            }
        }
        return 0; // return non-zero to abort parsing early
    };

    // 4. Parse: iterates all messages in the payload, invokes callbacks.
    Sml::Parser parser;
    rc = parser.Parse(payload, cbs);
    if (rc == -EBADMSG) { /* per-message CRC error */ }
}
```

---

## Example: Serializing a GetList request (transmit path)

Build a `PublicOpen.Req → GetList.Req → PublicClose.Req` triplet and wrap it in the transport frame.

```cpp
#include "Metering/SML/Serializer.h"
#include "Metering/SML/Transport.h"
#include <Kite/ByteStream.h>
#include <cstring>

static uint8_t smlBuf[256];  // raw SML payload (no transport framing)
static uint8_t txBuf[300];   // final framed bytes to send over UART

int BuildAndSendGetListRequest()
{
    // --- PublicOpen.Req ---
    Sml::PublicOpenReq openReq{};
    // transactionId — unique per request
    static const uint8_t kTxId[] = {0x01, 0x02, 0x03, 0x04};
    memcpy(openReq.clientId, kTxId, sizeof(kTxId));
    openReq.clientIdLen = sizeof(kTxId);
    // reqFileId — unique per file
    static const uint8_t kFileId[] = {0xAA, 0xBB};
    memcpy(openReq.reqFileId, kFileId, sizeof(kFileId));
    openReq.reqFileIdLen = sizeof(kFileId);
    // All optional fields (codepage, serverId, username, password, smlVersion)
    // left absent (hasXxx = false, default).

    // --- GetList.Req ---
    Sml::GetListReq getListReq{};
    memcpy(getListReq.clientId, kTxId, sizeof(kTxId));
    getListReq.clientIdLen = sizeof(kTxId);
    // listName absent → meter sends its default list.

    // --- PublicClose.Req ---
    Sml::PublicCloseReq closeReq{};
    // globalSignature absent (default).

    // 1. Serialize the SML payload (three messages, per-message CRC computed automatically).
    Kite::ByteStream payload(smlBuf, sizeof(smlBuf));
    Sml::Serializer serializer;
    int rc = serializer.BuildGetListRequest(payload, openReq, getListReq, closeReq);
    if (rc < 0) { return rc; }

    // 2. Wrap in transport frame (ESC framing + transport CRC16).
    Kite::ByteStream frame(txBuf, sizeof(txBuf));
    Sml::Transport transport;
    rc = transport.Encode(payload, frame);
    if (rc < 0) { return rc; } // -ENOSPC if txBuf too small

    // 3. Send frame.GetData()[0..frame.GetWritePos()-1] over UART / RS-485.
    // uart_tx(frame.GetData(), frame.GetWritePos());
    return 0;
}
```

---

## Example: Serializing a GetList.Res response

When the device acts as a meter and must respond with a `GetList.Res` containing a variable-length value list:

```cpp
#include "Metering/SML/Serializer.h"
#include "Metering/SML/Transport.h"
#include "Metering/SML/Message.h"

struct MeterData {
    uint32_t activeImportWh;
    uint32_t activeExportWh;
    int32_t  instantaneousW;
};

static uint8_t smlBuf[512];
static uint8_t txBuf[600];

int SendGetListResponse(const MeterData& data)
{
    // --- Envelope (transactionId, groupNo, abortOnError) ---
    Sml::Message envelope{};
    envelope.type = Sml::MessageType::GetListRes;
    static const uint8_t kTxId[] = {0x00, 0x01};
    memcpy(envelope.transactionId, kTxId, sizeof(kTxId));
    envelope.transactionIdLen = sizeof(kTxId);

    // --- GetListRes header fields ---
    Sml::GetListRes header{};
    static const uint8_t kServerId[] = {0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A};
    memcpy(header.serverId, kServerId, sizeof(kServerId));
    header.serverIdLen = sizeof(kServerId);
    // actSensorTime, listSignature, actGatewayTime left absent.

    // --- Entry provider callback ---
    struct ProviderCtx {
        const MeterData* data;
        int index; // which entry to emit next (0, 1, 2)
    };
    ProviderCtx provCtx{&data, 0};

    auto nextEntry = [](Sml::ListEntry& entry, bool& done, void* c) -> int {
        auto* ctx = static_cast<ProviderCtx*>(c);
        entry = {}; // zero-initialise

        static constexpr uint8_t kImport[6]  = {0x01,0x00,0x01,0x08,0x00,0xFF};
        static constexpr uint8_t kExport[6]  = {0x01,0x00,0x02,0x08,0x00,0xFF};
        static constexpr uint8_t kPower[6]   = {0x01,0x00,0x10,0x07,0x00,0xFF};

        switch (ctx->index++) {
        case 0:
            memcpy(entry.objName, kImport, 6); entry.objNameLen = 6;
            entry.hasUnit = true;  entry.unit   = 30;  // Wh
            entry.hasScaler = true; entry.scaler = 0;
            entry.value.type = Sml::ValueType::Uint32;
            entry.value.u32  = ctx->data->activeImportWh;
            break;
        case 1:
            memcpy(entry.objName, kExport, 6); entry.objNameLen = 6;
            entry.hasUnit = true;  entry.unit   = 30;  // Wh
            entry.hasScaler = true; entry.scaler = 0;
            entry.value.type = Sml::ValueType::Uint32;
            entry.value.u32  = ctx->data->activeExportWh;
            break;
        case 2:
            memcpy(entry.objName, kPower, 6); entry.objNameLen = 6;
            entry.hasUnit = true;  entry.unit   = 27;  // W
            entry.hasScaler = true; entry.scaler = 0;
            entry.value.type = Sml::ValueType::Int32;
            entry.value.i32  = ctx->data->instantaneousW;
            break;
        default:
            done = true;
            break;
        }
        return 0;
    };

    // 1. Serialize SML payload.
    Kite::ByteStream payload(smlBuf, sizeof(smlBuf));
    Sml::Serializer serializer;
    int rc = serializer.SerializeGetListRes(payload, envelope, header, nextEntry, &provCtx);
    if (rc < 0) { return rc; }

    // 2. Wrap in transport frame.
    Kite::ByteStream frame(txBuf, sizeof(txBuf));
    Sml::Transport transport;
    rc = transport.Encode(payload, frame);
    if (rc < 0) { return rc; }

    // 3. Transmit frame.GetData()[0..frame.GetWritePos()-1] over UART.
    return 0;
}
```

---

## Error codes

| Code                   | Meaning                                                                  |
| ---------------------- | ------------------------------------------------------------------------ |
| `0`                    | Success                                                                  |
| `-ENOSPC`              | Destination `ByteStream` ran out of space                                |
| `-ENODATA`             | `Transport::Decode`: no complete frame found in input                    |
| `-EBADMSG`             | CRC16 mismatch (transport or per-message)                                |
| `-EINVAL`              | Unexpected TL-field or list count during deserialization                 |
| `-ENOTSUP`             | `Message::Deserialize` encountered a `GetListRes` (use `Parser` instead) |
| non-zero from callback | Parsing aborted; value propagated from the callback                      |

---

## Logging

Each source file registers its own Zephyr logging module:

| Module name      | File                                                           |
| ---------------- | -------------------------------------------------------------- |
| `sml`            | `Codec.cpp` (and all Types / Messages `.cpp` files declare it) |
| `sml_message`    | `Message.cpp`                                                  |
| `sml_parser`     | `Parser.cpp`                                                   |
| `sml_serializer` | `Serializer.cpp`                                               |
| `sml_transport`  | `Transport.cpp`                                                |

Enable debug output in `app/log.conf`:

```conf
CONFIG_SML_LOG_LEVEL_DBG=y
```
