# MeshCore repeater with DS18B20 temperature reporting

[![Language: Lithuanian](https://img.shields.io/badge/language-Lietuvių-green)](README.md)
[![Language: English](https://img.shields.io/badge/language-English-blue)](README_EN.md)

[**Lietuvių**](README.md) | **English**

This modification adds **DS18B20 temperature measurement** to the MeshCore `simple_repeater` for the **Seeed Studio XIAO ESP32S3 + Wio-SX1262** (`xiao_s3_wio`). The repeater retains all standard MeshCore functionality and can send buffered measurements:

- as a private encrypted message to a specific Companion identified by its public key;
- to the MeshCore `#meshtemp` channel;
- through both methods at the same time.

The delivery methods are selected in `platformio.ini` by setting them to `1` or `0`.

> [!IMPORTANT]
> These changes were prepared for the official `meshcore-dev/MeshCore` repository at commit `75b04ef`, firmware `v1.18.0`. Manual adaptation may be required when using another MeshCore version.

## Contents

- [How it works](#how-it-works)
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
3. Every **60 minutes**, the buffered values are combined into a single message:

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
- It uses the `#meshtemp` channel and its shared key.
- The channel message is sent in `flood` mode.
- No ACK is expected for channel messages.

Repeater packet forwarding, administrator login, CLI, and OTA functionality remain unchanged.

## Hardware and wiring

### Required hardware

- Seeed Studio XIAO ESP32S3;
- Wio-SX1262;
- DS18B20 temperature sensor;
- 4.7 kΩ pull-up resistor.

### DS18B20 wiring

| DS18B20 wire | XIAO ESP32S3 pin |
|---|---|
| VDD, red | `3V3` |
| GND, black | `GND` |
| DQ / DATA, yellow | `D1`, GPIO2 |

A **4.7 kΩ** pull-up resistor is required between **DQ and 3V3**. Use three-wire mode. Two-wire parasite power mode is not supported.

When using another pin, set `DS18B20_PIN` to the GPIO number, not the `Dx` board label.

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
| `variants/xiao_s3_wio/platformio.ini` | `Xiao_S3_WIO_repeater_temp` environment |

Copy the files to the corresponding locations in the MeshCore project directory.

## Configuration

Open:

```text
variants/xiao_s3_wio/platformio.ini
```

Use the following environment:

```ini
[env:Xiao_S3_WIO_repeater_temp]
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
-D TEMP_CHANNEL_NAME='"#meshtemp"'
-D TEMP_CHANNEL_KEY='"54340995a7d029cd85c6fc2f82bd6520"'

; DS18B20 and intervals
-D DS18B20_PIN=2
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
| `TEMP_CHANNEL_NAME` | `#meshtemp` | Channel name |
| `TEMP_CHANNEL_KEY` | required when channel=`1` | 32-character hexadecimal channel key |
| `DS18B20_PIN` | `2` | DS18B20 GPIO number |
| `TEMP_SAMPLE_MIN` | `10` | Measurement interval in minutes |
| `TEMP_REPORT_MIN` | `60` | Report transmission interval in minutes |
| `TEMP_FIRST_SAMPLE_SEC` | `15` | Delay before the first measurement in seconds |
| `TEMP_DECIMALS` | `1` | Number of decimal places |
| `TEMP_MSG_PREFIX` | empty | Optional text added to the beginning of the message |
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

### Send only to the `#meshtemp` channel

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

### Visual Studio Code

1. Open the project with PlatformIO.
2. Select the `env:Xiao_S3_WIO_repeater_temp` environment.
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

- name: `#meshtemp`;
- channel key: `54340995a7d029cd85c6fc2f82bd6520`.

If the channel key does not match, the message cannot be decrypted.

## CLI commands

The commands are available through Serial and the remote administrator CLI:

| Command | Action |
|---|---|
| `temp` | Shows the sensor count, latest value, buffer contents, and time remaining until transmission |
| `temp send` | Immediately sends the buffered report through all enabled methods |

For testing, you can temporarily use:

```ini
-D TEMP_SAMPLE_MIN=1
-D TEMP_REPORT_MIN=6
```

The report will then be sent every six minutes and will normally contain six values.

## Serial diagnostics

When both delivery methods are enabled, startup and delivery logs should look similar to:

```text
[TEMP] DM gavejas: Companion Name (da1c3e9a...)
[TEMP] kanalas: #meshtemp (54340995a7d029cd85c6fc2f82bd6520), hash=XX
[TEMP] DS18B20 ant GPIO2, rasta jutikliu: 1
[TEMP] matavimas #1: 21.44 C
[TEMP] issiusta i kanala #meshtemp: 21.4;21.5;21.5;21.6;21.8;21.9
[TEMP] siunciu (flood, bandymas 1/3) -> Companion Name: 21.4;21.5;21.5;21.6;21.8;21.9
[TEMP] ACK gautas (bandymas 1) - zinute pristatyta
```

When DM delivery is disabled:

```text
[TEMP] DM siuntimas isjungtas (TEMP_SEND_DM=0)
```

If the log shows `rasta jutikliu: 0` or a value of `ERR`, check the DS18B20 wiring, GPIO number, and 4.7 kΩ resistor.

## Notes

- **Power saving:** when power saving is enabled, measurements may shift by approximately 30 seconds. The device does not sleep during DS18B20 conversion or while waiting for a DM ACK.
- **Undelivered DM:** after all delivery attempts fail, the message is discarded. New data is sent during the next reporting interval.
- **Possible duplicate DM:** if the message is delivered but the ACK does not reach the repeater, a retry may create a duplicate.
- **No channel ACK:** a Serial log entry confirming channel transmission means the packet was passed to the radio transmission path, but it does not confirm delivery to a specific receiver.
- **MeshCore updates:** newer versions may change the file structure or method signatures, so the modifications may need to be merged manually.

## License

Apply the license terms of the upstream MeshCore project to this modification. Third-party libraries remain subject to their own licenses.
