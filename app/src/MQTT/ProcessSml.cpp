/**
 * @file ProcessSml.cpp
 * @author hoffy98
 * @brief
 * @date 2026-05-12
 */
#include "ProcessSml.h"

#include <Kite/ByteStream.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include <cstdio>
#include <cstring>

#include "Metering/Obis.h"
#include "Metering/SML/Sml.h"
#include "Metering/Units.h"

LOG_MODULE_REGISTER(mqtt_sml, CONFIG_MQTT_PUBLISHER_LOG_LEVEL);

namespace MQTT
{

static int ParseSmlListEntry(const Sml::ListEntry& entry, Kite::ByteStream& jsonOut)
{
    Metering::Obis obis;
    memcpy(obis.bytes, entry.objName, entry.objNameLen);

    Metering::ShortObis short_obis;
    Metering::ShortenObis(obis, short_obis);

    char short_obis_str[20] = "";
    Metering::GetObisAsString(short_obis, short_obis_str, sizeof(short_obis_str));

    char obis_description[100] = "";
    Metering::GetObisDescription(short_obis, obis_description, sizeof(obis_description));

    char value_str[64] = "";
    switch (entry.value.type)
    {
    case Sml::ValueType::Boolean:
        snprintf(value_str, sizeof(value_str), "%s", entry.value.boolean ? "true" : "false");
        break;
    case Sml::ValueType::Int8:
        snprintf(value_str, sizeof(value_str), "%d", entry.value.i8);
        break;
    case Sml::ValueType::Int16:
        snprintf(value_str, sizeof(value_str), "%d", entry.value.i16);
        break;
    case Sml::ValueType::Int32:
        snprintf(value_str, sizeof(value_str), "%d", entry.value.i32);
        break;
    case Sml::ValueType::Int64:
        snprintf(value_str, sizeof(value_str), "%lld",
                 static_cast<long long>(entry.value.i64));
        break;
    case Sml::ValueType::Uint8:
        snprintf(value_str, sizeof(value_str), "%u", entry.value.u8);
        break;
    case Sml::ValueType::Uint16:
        snprintf(value_str, sizeof(value_str), "%u", entry.value.u16);
        break;
    case Sml::ValueType::Uint32:
        snprintf(value_str, sizeof(value_str), "%u", entry.value.u32);
        break;
    case Sml::ValueType::Uint64:
        snprintf(value_str, sizeof(value_str), "%llu",
                 static_cast<unsigned long long>(entry.value.u64));
        break;
    case Sml::ValueType::OctetString:
    {
        // hex needs 2 chars per byte + 1 for null, plus 2 for surrounding quotes
        char hex[sizeof(value_str) - 2];
        size_t hex_len =
            bin2hex(entry.value.strData, entry.value.strLen, hex, sizeof(hex));
        if (hex_len > 0)
        {
            snprintf(value_str, sizeof(value_str), "\"%.*s\"",
                     static_cast<int>(hex_len), hex);
        }
        else
        {
            snprintf(value_str, sizeof(value_str), "\"\"");
        }
        break;
    }
    case Sml::ValueType::Absent:
    default:
        snprintf(value_str, sizeof(value_str), "null");
        break;
    }

    char unit_str[32] = "";
    if (entry.hasUnit)
    {
        Metering::Unit unit = static_cast<Metering::Unit>(entry.unit);
        Metering::GetSiUnitDescription(unit, unit_str, sizeof(unit_str));
    }

    int scalar = entry.hasScaler ? entry.scaler : 0;

    int rc = jsonOut.WriteF(R"({"obis":"%s","description":"%s","value":%s,"unit":"%s","scaler":%d},)",
                            short_obis_str, obis_description, value_str, unit_str, scalar);

    if (rc < 0)
    {
        LOG_ERR("Failed to write JSON: %d", rc);
    }

    return 0;
}

int ProcessSmlData(const uint8_t* in, size_t inLen, uint8_t* out, size_t* outLen)
{
    int rc;

    Kite::ByteStream sml_transport_frame(const_cast<uint8_t*>(in), inLen, inLen);
    Kite::ByteStream sml_payload(512);
    Kite::ByteStream meter_reading_json(out, *outLen);

    Sml::Transport transport;

    rc = transport.Decode(sml_transport_frame, sml_payload);
    if (rc < 0)
    {
        LOG_ERR("Failed to decode SML transport frame: %d", rc);
        return rc;
    }

    Sml::ParserCallbacks cbs = {};

    cbs.ctx         = &meter_reading_json;
    cbs.onListEntry = [](const Sml::ListEntry& entry, void* ctx) -> int
    {
        Kite::ByteStream* json = static_cast<Kite::ByteStream*>(ctx);
        return ParseSmlListEntry(entry, *json);
    };

    meter_reading_json.Write('['); // Start of JSON array

    Sml::Parser parser;
    rc = parser.Parse(sml_payload, cbs);
    if (rc < 0)
    {
        LOG_ERR("Failed to parse SML payload: %d", rc);
        return rc;
    }

    // Remove trailing comma if present
    size_t write_pos = meter_reading_json.GetWritePos();
    uint8_t last_char;

    meter_reading_json.PeekAt(write_pos - 1, last_char);
    if (last_char == ',')
    {
        meter_reading_json.SeekWrite(write_pos - 1);
    }

    meter_reading_json.Write(']'); // End of JSON array

    *outLen = meter_reading_json.GetSize();

    return 0;
}

} // namespace MQTT