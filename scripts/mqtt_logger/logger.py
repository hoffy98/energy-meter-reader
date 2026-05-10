#!/usr/bin/env python3
"""MQTT Logger - subscribes to a broker topic and logs received messages."""

import argparse
import logging
import signal
import sys
from datetime import datetime, timezone

import paho.mqtt.client as mqtt


def _timestamp() -> str:
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%f")[:-3] + "Z"


def _hex_dump(data: bytes) -> str:
    """Return a formatted hex dump (hexdump -C style)."""
    lines = []
    for i in range(0, len(data), 16):
        chunk = data[i : i + 16]
        hex_part = " ".join(f"{b:02x}" for b in chunk)
        ascii_part = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
        lines.append(f"  {i:08x}  {hex_part:<47}  |{ascii_part}|")
    lines.append(f"  {len(data):08x}")
    return "\n".join(lines)


def _build_console_logger() -> logging.Logger:
    log = logging.getLogger("mqtt_logger")
    log.setLevel(logging.DEBUG)
    fmt = logging.Formatter("%(message)s")
    ch = logging.StreamHandler(sys.stdout)
    ch.setFormatter(fmt)
    log.addHandler(ch)
    return log


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Subscribe to an MQTT topic and log all received messages to a file."
    )
    parser.add_argument("broker", help="MQTT broker hostname or IP address")
    parser.add_argument("topic", help="MQTT topic to subscribe to (wildcards + and # supported)")
    parser.add_argument("-p", "--port", type=int, default=1883, help="Broker port (default: 1883)")
    parser.add_argument(
        "-l", "--log-file", default="mqtt.log", metavar="FILE",
        help="Output log file (default: mqtt.log)"
    )
    parser.add_argument(
        "--hex", action="store_true",
        help="Write hex dump of each payload to the log file instead of raw text"
    )
    parser.add_argument(
        "--timestamp", action="store_true",
        help="Prepend a UTC timestamp to each entry in the log file (default: off)"
    )
    parser.add_argument("-u", "--username", default=None, help="MQTT username")
    parser.add_argument("-P", "--password", default=None, help="MQTT password")
    parser.add_argument(
        "--client-id", default="", metavar="ID",
        help="MQTT client ID (default: auto-generated)"
    )
    parser.add_argument(
        "--qos", type=int, choices=[0, 1, 2], default=0,
        help="Subscription QoS level (default: 0)"
    )
    args = parser.parse_args()

    log = _build_console_logger()
    log_fh = open(args.log_file, "a", encoding="utf-8")

    def _write(entry: str) -> None:
        if args.timestamp:
            log_fh.write(f"[{_timestamp()}] {entry}\n")
        else:
            log_fh.write(entry + "\n")
        log_fh.flush()

    def on_connect(client, userdata, flags, reason_code, properties):
        ts = _timestamp()
        if reason_code == 0:
            log.info(f"[{ts}] Connected to {args.broker}:{args.port}")
            client.subscribe(args.topic, qos=args.qos)
            log.info(f"[{ts}] Subscribed to '{args.topic}' (QoS {args.qos})")
        else:
            log.error(f"[{ts}] Connection refused — reason code: {reason_code}")

    def on_message(client, userdata, msg):
        ts = _timestamp()
        payload_text = msg.payload.decode("utf-8", errors="replace")
        log.info(
            f"[{ts}] TOPIC={msg.topic}  QOS={msg.qos}  RETAIN={int(msg.retain)}"
            f"  LEN={len(msg.payload)}"
        )
        log.info(f"[{ts}] PAYLOAD: {payload_text}")
        if args.hex:
            dump = _hex_dump(msg.payload)
            log.info(f"[{ts}] HEX ({len(msg.payload)} bytes):\n{dump}")
            # In the file: optional timestamp line followed by the raw dump block
            if args.timestamp:
                log_fh.write(f"[{ts}]\n{dump}\n")
            else:
                log_fh.write(dump + "\n")
            log_fh.flush()
        else:
            _write(payload_text)

    def on_disconnect(client, userdata, flags, reason_code, properties):
        log.warning(f"[{_timestamp()}] Disconnected — reason code: {reason_code}")

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=args.client_id)
    client.on_connect = on_connect
    client.on_message = on_message
    client.on_disconnect = on_disconnect

    if args.username is not None:
        client.username_pw_set(args.username, args.password)

    def _shutdown(sig, frame):
        log.info(f"[{_timestamp()}] Shutting down (signal {sig})...")
        log_fh.close()
        client.disconnect()
        sys.exit(0)

    signal.signal(signal.SIGINT, _shutdown)
    signal.signal(signal.SIGTERM, _shutdown)

    log.info(f"[{_timestamp()}] Connecting to {args.broker}:{args.port} ...")
    try:
        client.connect(args.broker, args.port)
    except Exception as exc:
        log.error(f"[{_timestamp()}] Failed to connect: {exc}")
        log_fh.close()
        sys.exit(1)

    client.loop_forever()


if __name__ == "__main__":
    main()
