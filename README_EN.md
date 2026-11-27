# MeshCore repeater with DS18B20 temperature reporting

[![Language: Lithuanian](https://img.shields.io/badge/language-Lietuvių-green)](README.md)
[![Language: English](https://img.shields.io/badge/language-English-blue)](README_EN.md)

[**Lietuvių**](README.md) | **English**

This modification adds **DS18B20 temperature measurement** to the MeshCore `simple_repeater` for the **Seeed Studio XIAO ESP32S3 + Wio-SX1262** (`xiao_s3_wio`) or **XIAO nRF52840 + Wio-SX1262** (`xiao_nrf52`). The repeater retains all standard MeshCore functionality and can send buffered measurements:

- as a private encrypted message to a specific Companion identified by its public key;
- to the MeshCore `#temp` channel;
- through both methods at the same time.

The delivery methods are selected in `platformio.ini` by setting them to `1` or `0`.

Up to **four DS18B20 sensors** can share one DATA wire; each sensor's data is sent in a **separate message**.

> [!IMPORTANT]
> These changes were prepared for the official `meshcore-dev/MeshCore` repository at commit `75b04ef`, firmware `v1.18.0`. Manual adaptation may be required when using another MeshCore version.

> [!NOTE]
> Multi-sensor support and the XIAO nRF52840 environment were added later. Verify them on your own hardware before relying on them.

## Contents

- [How it works](#how-it-works)
- [Multiple sensors](#multiple-sensors)
- [Hardware and wiring](#hardware-and-wiring)
- [Installation](#installation)
- [Configuration](#configuration)
- [Selecting a delivery method](#selecting-a-delivery-method)
- [Building and uploading](#building-and-uploading)
- [Companion and channel setup](#companion-and-channel-setup)
- [CLI commands](#cli-commands)
- [Serial diagnostics](#serial-diagnostics)
- [Notes](#notes)

## How it works

With the default configuration:

1. The first measurement is taken **15 seconds** after startup.
2. Temperature is measured every **10 minutes**.
3. Every **60 minutes**, the buffered values are combined into a single message (one per sensor, see [Multiple sensors](#multiple-sensors)):

```text
21.4;21.5;21.5;21.6;21.8;21.9
```

If a measurement fails, `ERR` is inserted at the corresponding position:

```text
21.4;21.5;ERR;21.6;21.8;21.9
```

### Private Companion message

- The first attempt is sent using `flood` if the route to the Companion is not yet known.
- After an ACK is received, the route is stored and subsequent messages are sent using `direct`.
- The ACK timeout is 30 seconds for `flood` and 12 seconds for `direct`.
- If no ACK is received, delivery is retried up to three times. If `direct` fails, the next attempt uses `flood`.

### Channel message

- The report is sent as a MeshCore `GRP_TXT` channel message.
- It uses the `#temp` channel and its shared key.
- The channel message is sent in `flood` mode.
- No ACK is expected for channel messages.

Repeater packet forwarding, administrator login, CLI, and OTA functionality remain unchanged.

## Multiple sensors

**1–4 DS18B20** sensors can share one 1-Wire line. The number of sensors is set with `TEMP_SENSOR_COUNT` (default `1`).

- Wire all sensors in parallel: all VDD to `3V3`, all GND to `GND`, all DQ to the same pin. **One** 4.7 kΩ resistor between DQ and 3V3 is enough.
- All sensors are measured at the same time, at the same interval.
- Each sensor's data is sent in a **separate message** with its own label, for example:

```text
T1:21.4;21.5;21.5;21.6;21.8;21.9
T2:19.8;19.9;19.9;20.0;20.1;20.1
T3:5.2;5.1;5.1;5.0;5.0;4.9
```

- Messages are sent one after another with a `TEMP_MSG_GAP_MS` pause between them (default 4 s). With private messages, the next one is sent only after the previous ACK arrives or all attempts are used.
- Labels are changed with `TEMP_SENSOR1_LABEL`, `TEMP_SENSOR2_LABEL`, and so on. When `TEMP_SENSOR_COUNT=1`, `TEMP_MSG_PREFIX` is used instead.
- The `temp` command shows the latest values of all sensors, for example `jut:3/3 pask:21.50/19.80/ERR buf:4 siunt.po:1800s`.

### Sensor order

Sensors `T1`, `T2`, and `T3` are assigned in the order they are found on the bus, and their ROM addresses are printed in the Serial log. If a sensor later stops responding, its slot is kept and shows `ERR`, and the others do not shift. However, the order may change after a reboot.

To make `T1` always the same physical sensor, copy the addresses from the log into `platformio.ini`:

```ini
-D TEMP_SENSOR_COUNT=3
-D TEMP_SENSOR1_ADDR='"28FF641E8D3C0479"'
-D TEMP_SENSOR2_ADDR='"28AA1B2C3D4E5F60"'
-D TEMP_SENSOR3_ADDR='"28BB7788990011AA"'
```

## Hardware and wiring

### Required hardware

- Seeed Studio XIAO ESP32S3 or XIAO nRF52840;
- Wio-SX1262;
- DS18B20 temperature sensor (or several, see [Multiple sensors](#multiple-sensors));
- 4.7 kΩ pull-up resistor.

### DS18B20 wiring

| DS18B20 wire | XIAO ESP32S3 | XIAO nRF52840 |
|---|---|---|
| VDD, red | `3V3` | `3V3` |
| GND, black | `GND` | `GND` |
| DQ / DATA, yellow | `D1`, GPIO2 | `D0` |

A **4.7 kΩ** pull-up resistor is required between **DQ and 3V3**. Use three-wire mode. Two-wire parasite power mode is not supported.

When using another pin on the ESP32S3 board, set `DS18B20_PIN` to the GPIO number, not the `Dx` board label.

On the XIAO nRF52840, use `-D DS18B20_PIN=D0`. Pins D1–D5 and D8–D10 are used by the Wio-SX1262, and D6/D7 are configured as I2C in `platformio.ini`. Check `variants/xiao_nrf52/variant.h` before soldering.

## Installation

### 1. Download MeshCore

```bash
git clone https://github.com/meshcore-dev/MeshCore.git
cd MeshCore
git checkout 75b04ef
```

### 2. Copy the modified files

| File | Purpose |
|---|---|
| `examples/simple_repeater/TempReporter.h` | DS18B20 reading, measurement buffer, and timers |
| `examples/simple_repeater/MyMesh.h` | Temperature module declarations and delivery-method selection |
| `examples/simple_repeater/MyMesh.cpp` | DM, channel, ACK, retry, and CLI logic |
| `variants/xiao_s3_wio/platformio.ini` | `Xiao_S3_WIO_repeater_temp` environment (ESP32S3) |
| `variants/xiao_nrf52/platformio.ini` | `Xiao_nrf52_repeater_temp` environment (nRF52840) |

Copy the files to the corresponding locations in the MeshCore project directory. `TempReporter.h`, `MyMesh.h`, and `MyMesh.cpp` are shared by both boards; only `platformio.ini` differs.

## Configuration

Open the `platformio.ini` for your board:

```text
variants/xiao_s3_wio/platformio.ini    (ESP32S3)
variants/xiao_nrf52/platformio.ini     (nRF52840)
```

Use the following environment:

```ini
[env:Xiao_S3_WIO_repeater_temp]        ; ESP32S3
[env:Xiao_nrf52_repeater_temp]         ; nRF52840
```

Example configuration:

```ini
-D WITH_TEMP_REPORT=1

; 1 = enabled, 0 = disabled
-D TEMP_SEND_DM=1
-D TEMP_SEND_CHANNEL=1

; Private Companion message
-D TEMP_DEST_NAME='"Companion Name"'
-D TEMP_DEST_PUBKEY='"<64-character Companion public key>"'

; MeshCore channel
-D TEMP_CHANNEL_NAME='"#temp"'
-D TEMP_CHANNEL_KEY='"<#temp public key>"'

; DS18B20 and intervals
-D DS18B20_PIN=2                ; nRF52840: D0
-D TEMP_SENSOR_COUNT=1          ; 1..4 sensors
-D TEMP_SAMPLE_MIN=10
-D TEMP_REPORT_MIN=60
-D TEMP_FIRST_SAMPLE_SEC=15
-D TEMP_DECIMALS=1
-D TEMP_MAX_ATTEMPTS=3
```

> [!CAUTION]
> If the repository is public, decide before publishing whether you want to store the actual Companion public key, channel key, and `ADMIN_PASSWORD` in it. Secret or private values can be kept in a separate PlatformIO configuration file that is not committed to Git.

### Configuration options

| Define | Default | Purpose |
|---|---:|---|
| `WITH_TEMP_REPORT` | none | Enables temperature-reporting functionality |
| `TEMP_SEND_DM` | `1` | Enables or disables private Companion delivery |
| `TEMP_SEND_CHANNEL` | `1` | Enables or disables channel delivery |
| `TEMP_DEST_PUBKEY` | required when DM=`1` | Companion public key, 64 hexadecimal characters |
| `TEMP_DEST_NAME` | `companion` | Recipient name used in Serial logs |
| `TEMP_CHANNEL_NAME` | `#temp` | Channel name |
| `TEMP_CHANNEL_KEY` | required when channel=`1` | 32-character hexadecimal channel key |
| `DS18B20_PIN` | `2` | DS18B20 GPIO number (ESP32S3) or pin label (nRF52840, e.g. `D0`) |
| `TEMP_SENSOR_COUNT` | `1` | Number of sensors, 1 to 4 |
| `TEMP_SENSOR1_LABEL` … `TEMP_SENSOR4_LABEL` | `T1:` … `T4:` | Message prefix for each sensor (when more than one sensor) |
| `TEMP_SENSOR1_ADDR` … `TEMP_SENSOR4_ADDR` | not set | Optional fixed sensor ROM address, 16 hexadecimal characters |
| `TEMP_MSG_GAP_MS` | `4000` | Pause between messages of different sensors, in ms |
| `TEMP_MSG_MAX_LEN` | `120` | Maximum text length of one message |
| `TEMP_SAMPLE_MIN` | `10` | Measurement interval in minutes |
| `TEMP_REPORT_MIN` | `60` | Report transmission interval in minutes |
| `TEMP_FIRST_SAMPLE_SEC` | `15` | Delay before the first measurement in seconds |
| `TEMP_DECIMALS` | `1` | Number of decimal places |
| `TEMP_MSG_PREFIX` | empty | Optional text added to the beginning of the message (only when `TEMP_SENSOR_COUNT=1`) |
| `TEMP_ERR_TEXT` | `ERR` | Marker used for a failed measurement |
| `TEMP_MAX_ATTEMPTS` | `3` | Number of DM delivery attempts, from 1 to 4 |
| `TEMP_ACK_TIMEOUT_FLOOD_MS` | `30000` | ACK timeout after `flood`, in milliseconds |
| `TEMP_ACK_TIMEOUT_DIRECT_MS` | `12000` | ACK timeout after `direct`, in milliseconds |

## Selecting a delivery method

Only these two lines in `platformio.ini` need to be changed:

```ini
-D TEMP_SEND_DM=1
-D TEMP_SEND_CHANNEL=1
```

### Send through both methods

```ini
-D TEMP_SEND_DM=1
-D TEMP_SEND_CHANNEL=1
```

### Send only to the `#temp` channel

```ini
-D TEMP_SEND_DM=0
-D TEMP_SEND_CHANNEL=1
```

### Send only as a private Companion message

```ini
-D TEMP_SEND_DM=1
-D TEMP_SEND_CHANNEL=0
```

### Disable both methods

The following combination is not allowed:

```ini
-D TEMP_SEND_DM=0
-D TEMP_SEND_CHANNEL=0
```

The build will stop with the following error:

```text
Bent vienas siuntimo metodas turi buti ijungtas
```

When a method is disabled, its key parameters do not need to be removed. The corresponding code is excluded at compile time.

## Building and uploading

### PlatformIO command line

```bash
pio run -e Xiao_S3_WIO_repeater_temp
pio run -e Xiao_S3_WIO_repeater_temp -t upload
pio device monitor -b 115200
```

XIAO nRF52840:

```bash
pio run -e Xiao_nrf52_repeater_temp
pio run -e Xiao_nrf52_repeater_temp -t upload
```

### Visual Studio Code

1. Open the project with PlatformIO.
2. Select the `env:Xiao_S3_WIO_repeater_temp` environment (or `env:Xiao_nrf52_repeater_temp`).
3. Run **Build**.
4. Run **Upload**.
5. Use **Monitor** at 115200 baud for Serial diagnostics.

If the XIAO does not appear as a serial port, hold **BOOT**, connect the USB cable, release **BOOT**, and retry the upload.

If a MeshCore repeater was already running on the board and SPIFFS has not been erased, the device key, settings, ACL, and ID are retained.

## Companion and channel setup

### When using private-message delivery

The Companion can decrypt the message only when the repeater is present in its contact list.

1. Send an advert from the repeater.
2. Check **Contacts** in the MeshCore app.
3. If automatic contact addition is disabled, add the repeater manually.
4. Synchronize the repeater clock using **Sync clock** or the CLI command:

```text
time <unix_epoch>
```

### When using channel delivery

The Companion or another receiver must have a channel with the same:

- name: `#temp`;
- channel key: `xxxx...xxxx`.

If the channel key does not match, the message cannot be decrypted. With several sensors, each sensor's message appears separately in the channel.

## CLI commands

The commands are available through Serial and the remote administrator CLI:

| Command | Action |
|---|---|
| `temp` | Shows the number of sensors found, the latest value of each sensor, the buffer size, and time remaining until transmission |
| `temp send` | Immediately sends the buffered report (one message per sensor) through all enabled methods |

For testing, you can temporarily use:

```ini
-D TEMP_SAMPLE_MIN=1
-D TEMP_REPORT_MIN=6
```

The report will then be sent every six minutes and will normally contain six values.

`temp send` only works when the buffer already contains at least one measurement (the first one is taken after `TEMP_FIRST_SAMPLE_SEC`). Otherwise you get `Err - buferis tuscias`.

## Serial diagnostics

When both delivery methods are enabled, startup and delivery logs should look similar to:

```text
[TEMP] DM gavejas: Companion Name (da1c3e9a...)
[TEMP] kanalas: #temp (xxx...xxxx), hash=XX
[TEMP] DS18B20 ant GPIO2, nustatyta jutikliu: 3
[TEMP] jutiklis 1 (T1:): 28FF641E8D3C0479
[TEMP] jutiklis 2 (T2:): 28AA1B2C3D4E5F60
[TEMP] jutiklis 3 (T3:): 28BB7788990011AA
[TEMP] rasta jutikliu laide: 3
[TEMP] matavimas #1: 1=21.44 2=19.80 3=ERR C
[TEMP] issiusta i kanala #temp: T1:21.4;21.5;21.5;21.6;21.8;21.9
[TEMP] siunciu (flood, bandymas 1/3) -> Companion Name: T1:21.4;21.5;21.5;21.6;21.8;21.9
[TEMP] ACK gautas (bandymas 1) - zinute pristatyta
```

When DM delivery is disabled:

```text
[TEMP] DM siuntimas isjungtas (TEMP_SEND_DM=0)
```

If the log shows `rasta jutikliu laide: 0`, `jutiklis N ...: nerastas`, or a value of `ERR`, check the DS18B20 wiring, pin number, and 4.7 kΩ resistor. Some sensors may be missing while the others keep working.

## Notes

- **Power saving:** when power saving is enabled, measurements may shift by approximately 30 seconds. The device does not sleep during DS18B20 conversion or while waiting for a DM ACK.
- **Multiple sensors and DM:** each sensor's message is sent and acknowledged separately, so a full report with 3 sensors needs more airtime. Channel messages are not sent all at once but with `TEMP_MSG_GAP_MS` pauses.
- **nRF52840:** `OneWire` uses the generic (slower) GPIO code. If the Serial log always shows `ERR`, check the wiring and resistor first. If the nRF52 board sleeps, measurement timing may drift slightly.
- **Undelivered DM:** after all delivery attempts fail, the message is discarded. New data is sent during the next reporting interval.
- **Possible duplicate DM:** if the message is delivered but the ACK does not reach the repeater, a retry may create a duplicate.
- **No channel ACK:** a Serial log entry confirming channel transmission means the packet was passed to the radio transmission path, but it does not confirm delivery to a specific receiver.
- **MeshCore updates:** newer versions may change the file structure or method signatures, so the modifications may need to be merged manually.

## License

Apply the license terms of the upstream MeshCore project to this modification. Third-party libraries remain subject to their own licenses.
