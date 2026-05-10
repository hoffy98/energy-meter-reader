# mqtt_logger

A command-line tool that subscribes to an MQTT broker topic and logs all received messages to a file with timestamps. Optionally logs a full hex dump of each payload.

## Installation

```bash
pip install -r requirements.txt
```

## Usage

```
python logger.py [options] <broker> <topic>
```

### Positional arguments

| Argument | Description |
|----------|-------------|
| `broker` | MQTT broker hostname or IP address |
| `topic`  | MQTT topic to subscribe to (wildcards `+` and `#` are supported) |

### Options

| Flag | Default | Description |
|------|---------|-------------|
| `-p`, `--port PORT` | `1883` | Broker TCP port |
| `-l`, `--log-file FILE` | `mqtt.log` | Output log file |
| `--hex` | off | Write a hex dump of each payload to the log file instead of raw text |
| `--timestamp` | off | Prepend a UTC timestamp to each entry in the log file |
| `-u`, `--username USER` | — | MQTT username |
| `-P`, `--password PASS` | — | MQTT password |
| `--client-id ID` | auto | MQTT client ID |
| `--qos {0,1,2}` | `0` | Subscription QoS level |

## Examples

Subscribe to all messages on `sensors/#` and write to `sensors.log`:

```bash
python logger.py 192.168.1.10 "sensors/#" -l sensors.log
```

With hex dump and timestamps in the log file:

```bash
python logger.py 192.168.1.10 "sensors/#" -l sensors.log --hex --timestamp
```

Connect with authentication on a non-default port:

```bash
python logger.py mqtt.example.com "device/+/data" -p 8883 -u myuser -P mypassword -l device.log
```

## Log format

The **log file** contains only the payload data. stdout always shows full metadata (topic, QoS, retain, length).

**Default (raw text):**
```
23.5
```

**With `--timestamp`:**
```
[2026-05-09T12:34:56.789Z] 23.5
```

**With `--hex`:**
```
  00000000  32 33 2e 35                                       |23.5|
  00000004
```

**With `--hex --timestamp`:**
```
[2026-05-09T12:34:56.789Z]
  00000000  32 33 2e 35                                       |23.5|
  00000004
```

Press `Ctrl+C` to stop.
