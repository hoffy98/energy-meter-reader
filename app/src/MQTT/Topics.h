/**
 * @file Topics.h
 * @author hoffy98
 * @brief MQTT topic definitions for Home Assistant integration of the IR energy meter reader.
 * @date 2026-05-09
 */
#pragma once

#define METER_ID "0"

/**
 * @brief Home Assistant MQTT auto-discovery topic — import energy sensor.
 *
 * Published once with @c retain=true so Home Assistant registers the entity
 * automatically on broker connect or HA restart.
 */
constexpr const char* MQTT_TOPIC_HOME_ASSISTANT_DISCOVERY_IMPORT =
    "homeassistant/sensor/energy_meter_" METER_ID "_import/config";

/** @brief HA auto-discovery JSON payload for the import energy sensor entity. */
constexpr const char* MQTT_TOPIC_HOME_ASSISTANT_DISCOVERY_IMPORT_PAYLOAD =
    "{\"name\":\"Import Energy\","
    "\"unique_id\":\"energy_meter_" METER_ID "_import\","
    "\"state_topic\":\"meterreader/energy_meter_" METER_ID "/state\","
    "\"availability_topic\":\"meterreader/energy_meter_" METER_ID "/availability\","
    "\"payload_available\":\"online\","
    "\"payload_not_available\":\"offline\","
    "\"value_template\":\"{{ value_json.import_energy_kwh }}\","
    "\"unit_of_measurement\":\"kWh\","
    "\"device_class\":\"energy\","
    "\"state_class\":\"total_increasing\","
    "\"availability_mode\":\"latest\","
    "\"device\":{"
    "\"identifiers\":[\"energy_meter_" METER_ID "\"],"
    "\"name\":\"IR Meter Reader\","
    "\"model\":\"IR Meter Reader\"}"
    "}";

/** @copydoc MQTT_TOPIC_HOME_ASSISTANT_DISCOVERY_IMPORT */
constexpr const char* MQTT_TOPIC_HOME_ASSISTANT_DISCOVERY_EXPORT =
    "homeassistant/sensor/energy_meter_" METER_ID "_export/config";

/** @brief HA auto-discovery JSON payload for the export energy sensor entity. */
constexpr const char* MQTT_TOPIC_HOME_ASSISTANT_DISCOVERY_EXPORT_PAYLOAD =
    "{\"name\":\"Export Energy\","
    "\"unique_id\":\"energy_meter_" METER_ID "_export\","
    "\"state_topic\":\"meterreader/energy_meter_" METER_ID "/state\","
    "\"availability_topic\":\"meterreader/energy_meter_" METER_ID "/availability\","
    "\"payload_available\":\"online\","
    "\"payload_not_available\":\"offline\","
    "\"value_template\":\"{{ value_json.export_energy_kwh }}\","
    "\"unit_of_measurement\":\"kWh\","
    "\"device_class\":\"energy\","
    "\"state_class\":\"total_increasing\","
    "\"availability_mode\":\"latest\","
    "\"device\":{"
    "\"identifiers\":[\"energy_meter_" METER_ID "\"],"
    "\"name\":\"IR Meter Reader\","
    "\"model\":\"IR Meter Reader\"}"
    "}";

/**
 * @brief Base device topic.
 *
 * Root topic prefix for all energy_meter_" METER_ID " messages.
 */
constexpr const char* MQTT_TOPIC_DEVICE = "meterreader/energy_meter_" METER_ID;

/**
 * @brief Energy meter state topic.
 *
 * Published periodically with the latest meter readings.
 *
 * @par Payload format (JSON)
 * @code{.json}
 * {
 *   "import_energy_kwh": <float>,
 *   "export_energy_kwh": <float>
 * }
 * @endcode
 */
constexpr const char* MQTT_TOPIC_DEVICE_STATUS =
    "meterreader/energy_meter_" METER_ID "/state";

/**
 * @brief Device availability topic.
 *
 * Published with @c retain=true whenever the connection state changes.
 * The MQTT last will is configured to publish @c "offline" on unexpected
 * disconnect, so Home Assistant reflects the correct availability state.
 *
 * @par Payload
 * - @c "online"  — device is connected and operational
 * - @c "offline" — device has disconnected (also sent as last will)
 */
constexpr const char* MQTT_TOPIC_DEVICE_AVAILABILITY =
    "meterreader/energy_meter_" METER_ID "/availability";

/**
 * @brief Device diagnostic topic.
 *
 * Published periodically with low-level diagnostic information.
 *
 * @par Payload format (JSON)
 * @code{.json}
 * {
 *   "wifi_rssi_dbm": <int>
 * }
 * @endcode
 */
constexpr const char* MQTT_TOPIC_DEVICE_DIAGNOSTIC =
    "meterreader/energy_meter_" METER_ID "/diagnostic";
