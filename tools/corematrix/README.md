# WLED for M5Stack CoreMatrix

An unofficial build for the [M5Stack CoreMatrix C158](https://docs.m5stack.com/en/core/CoreMatrix) with ESP32-C61HR8, 16 MB flash and 8 MB PSRAM. It drives the onboard 16 × 16 white LED matrix and receives WLED Audio Sync v2 from Music Assistant. The board needs no microphone.

[**Install over USB with ESP Launchpad**](https://espressif.github.io/esp-launchpad/?flashConfigURL=https://raw.githubusercontent.com/wardmatter/WLED/corematrix/tools/corematrix/launchpad.toml)

## Install the tested build

Back up the device first. A USB factory install replaces the firmware and settings. Use a data cable and desktop Chrome or Edge. Close serial monitors, select Connect in ESP Launchpad, choose the USB JTAG/serial port and flash CoreMatrix. If the device cannot connect, hold the power button to enter download mode.

For an existing CoreMatrix WLED installation with this partition layout, use [the OTA image](firmware/CoreMatrix.ota.bin) under Config → Security & Updates → Manual OTA Update. The [factory image](firmware/CoreMatrix.factory.bin) starts at address 0x0. Verify downloads against [SHA-256 checksums](firmware/SHA256SUMS).

## Connect Music Assistant

1. Join **WLED-AP** with password `wled1234` and open [4.3.2.1](http://4.3.2.1). Configure Wi-Fi and change the default AP password.
2. In WLED, check **Config → Usermods → AudioReactive**. Receive mode on port 11988 is enabled by default.
3. In Music Assistant, add [WLED Audio Sync](https://github.com/music-assistant/server/tree/2.11.3/music_assistant/providers/wled_audio_sync). Group its virtual player with a speaker. Both devices need multicast connectivity to 239.0.0.1 on the same UDP port. The plugin uses Sendspin on the server.
4. Select **GEQ** and set the band count to maximum for one column per band. Save it under Presets with **Apply at boot** to keep it after a restart. During playback, Info should report “UDP sound sync - receiving” and “v2”.

To try the included state without overwriting saved presets, substitute your WLED hostname or IP address below.

```sh
curl -f -H 'Content-Type: application/json' --data-binary @geq.json http://wled.local/json/state
```

## Display limits

The TM1680 has one bit per pixel and 16 global brightness steps. GEQ bars and peak markers use solid white to avoid gaps. Other effects use ordered dithering. The layout is fixed to one panel on GPIO 0 and 1. External strips, buttons, IMU and buzzer are outside this build.

## Build from source

[WLED](https://github.com/wled/WLED) is pinned by full commit in [upstream.sha](upstream.sha). The tested baseline is 17.0.0-devV5 at [8993580](https://github.com/wled/WLED/commit/89935805143e073e5f85a3d02e934c276517281b). The build applies the difference between the pinned upstream revision and the checked-out fork commit to a clean upstream tree. Merge upstream and update the pin together.

Use Node 22, Python 3.12, Git, a C++17 compiler and pioarduino 6.2.1. From this directory, run `./build.sh` to fetch the pinned source, apply the patch, run host and UI tests, build the firmware and validate the images. The C61 requires RV32IMAC for both compilation and linking.

Each push to `corematrix` creates a downloadable Actions artifact named for the commit. ESP Launchpad stays on the hardware-tested version until a new release is selected. Rebuilds can differ in timestamps and other build metadata.

Distributed under the [EUPL 1.2 or later](../../LICENSE). See the upstream project for contributors and third-party notices.
