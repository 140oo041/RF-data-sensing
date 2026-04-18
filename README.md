# RF Distance Sensing with DWM3000 and ESP-IDF

This repository contains an ESP-IDF firmware project for RF-based distance sensing using Qorvo/Decawave DW3000 UWB hardware, such as DWM3000 modules. The app uses the DW3000 source driver together with `libdeca` to perform two-way ranging (TWR) on an `esp32` target.

## What the firmware does today

The current application entrypoint is [`main/main.c`](./main/main.c). On boot it:

- initializes the DW3000 hardware and interrupt handling
- configures the PHY and antenna delay
- starts the MAC/ranging stack from `libdeca`
- enters a loop that continuously tries to start TWR measurements

The default code is currently built in `TX` mode and calls:

```c
twr_start(0x0001);
```

The app also includes a Bluetooth helper using `espressif/ble_conn_mgr`, but `app_main()` currently calls `test_twr()` directly, so BLE is not active unless you wire that path back in yourself.

## Project layout

```text
.
|- main/
|  |- main.c                  Application entrypoint
|  |- patterns.h              Periodic advertising payload data
|  |- idf_component.yml       Component dependencies
|- components/
|  |- libdeca/                Higher-level UWB helpers and TWR implementation
|  |- dw3000-decadriver-source/
|     |- platform/esp-idf/    ESP-IDF port of the DW3000 driver
|- sdkconfig                  Current project configuration
|- CMakeLists.txt             ESP-IDF project build configuration
```

## Hardware and pin mapping

The checked-in `sdkconfig` is set up for an `esp32` target with the following DW3000 wiring:

| Signal | GPIO |
| --- | --- |
| IRQ | 4 |
| RESET | 22 |
| WAKEUP | 21 |
| MOSI | 23 |
| MISO | 19 |
| SCLK | 18 |
| CS | 5 |

Configured max SPI speed:

- `22 MHz`

If your board uses different pins, update them through `idf.py menuconfig` under the DW3000 component settings or edit the relevant `CONFIG_DW3000_*` values in `sdkconfig`.

## Requirements

- ESP-IDF installed and exported in your shell
- An ESP32 development board
- A DW3000/DWM3000 UWB module wired to the ESP32
- A second compatible UWB node if you want real ranging between devices

This project includes local component sources for:

- `libdeca`
- `dw3000-decadriver-source`

The `main` component also declares these managed dependencies:

- `espressif/ble_conn_mgr`
- `espp/nvs`

## Build and flash

From the repository root:

```bash
idf.py set-target esp32
idf.py build
idf.py -p <PORT> flash monitor
```

Example on Windows:

```bash
idf.py -p COM5 flash monitor
```

## Running two-way ranging

The code in [`main/main.c`](./main/main.c) is a starting point, not a polished multi-node configuration. Before expecting good ranging results on two boards, review these values:

- `PANID` is hardcoded to `100`
- `MAC16` is hardcoded to `1`
- the ranging target is hardcoded to `0x0001`
- `TX` is enabled by default and `RX` is not

For a basic two-board setup, you will usually want to:

1. give each device a unique short address
2. keep both devices on the same PAN ID
3. build one node as initiator (`TX`) and the other as responder (`RX`)
4. make the initiator target the responder's short address

The responder path already exists in `test_twr()`:

```c
dwmac_set_rx_reenable(true);
dwt_forcetrxoff();
dwt_rxenable(DWT_START_RX_IMMEDIATE);
```

## Tuning notes

`libdeca` defines:

```c
#define TWR_PROCESSING_DELAY 3000 /* us */
```

If you see timing-related transmit errors during ranging, both nodes may need a larger processing delay. This is described in [`components/libdeca/README.md`](./components/libdeca/README.md). Any change to that delay should be kept consistent across both devices.

You may also need to calibrate antenna delay for your hardware if you want better absolute distance accuracy.

## Useful files to customize first

- [`main/main.c`](./main/main.c): application flow, node role, addresses, ranging target
- [`sdkconfig`](./sdkconfig): target, SPI pins, IRQ/reset/wakeup pins, SPI speed
- [`main/patterns.h`](./main/patterns.h): BLE periodic advertising payload if you enable Bluetooth

## Troubleshooting

### `src refspec main does not match any`

If you see this when pushing to GitHub, it usually means your local repository does not have a branch named `main` yet, or you have not created the first commit. Typical fixes are:

```bash
git branch --show-current
git add .
git commit -m "Initial commit"
git push -u origin main
```

If your branch is named `master`, push that branch instead or rename it to `main`.

## Notes

- The repository currently contains local copies of upstream driver/helper code under `components/`.
- The checked-in `build/` directory is generated output and not required to understand the source layout.
- BLE support appears to be experimental/in-progress in this app snapshot.
