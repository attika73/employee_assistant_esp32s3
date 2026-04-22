# Employee Assistant (ESP-IDF + LVGL + MQTT)

Starter repo for the **Waveshare ESP32-S3 Touch AMOLED 1.75** board.

## What this repo does

- boots on ESP32-S3
- initializes the Waveshare board support package
- starts the AMOLED display + LVGL
- shows a first round-screen UI
- connects to Wi-Fi in STA mode
- starts MQTT and publishes a simple online status message

## Project layout

```text
employee_assistant_esp32s3/
├── CMakeLists.txt
├── idf_component.yml
├── sdkconfig.defaults
├── main/
│   ├── CMakeLists.txt
│   └── app_main.c
├── components/
│   ├── bsp_board/
│   │   ├── include/bsp_board.h
│   │   ├── bsp_board.c
│   │   ├── bsp_display.c
│   │   ├── bsp_touch.c
│   │   ├── bsp_audio.c
│   │   └── CMakeLists.txt
│   ├── ui/
│   │   ├── include/ui.h
│   │   ├── ui.c
│   │   └── CMakeLists.txt
│   └── net/
│       ├── include/net.h
│       ├── wifi.c
│       ├── mqtt_client.c
│       └── CMakeLists.txt
└── README.md
```

## Requirements

- ESP-IDF **5.5.x**
- internet access on first build so Component Manager can download:
  - `waveshare/esp32_s3_touch_amoled_1_75`
  - `espressif/mqtt`

## Why IDF 5.5.x

The official Waveshare BSP for this board requires **ESP-IDF >= 5.5**, and the current Component Registry page lists version **2.0.6** as latest. The BSP depends on the CO5300 panel driver, CST9217 touch driver, LVGL, codec support, and related helper components.

## Build steps

### 1. Unzip and open the project
```bash
cd employee_assistant_esp32s3
```

### 2. Set target
```bash
idf.py set-target esp32s3
```

### 3. Edit Wi-Fi and MQTT placeholders

In `components/net/wifi.c` change:

- `YOUR_WIFI_SSID`
- `YOUR_WIFI_PASSWORD`

In `components/net/mqtt_client.c` change:

- `CONFIG_EMPLOYEE_MQTT_URI`
- `CONFIG_EMPLOYEE_MQTT_TOPIC`

### 4. Build
```bash
idf.py build
```

### 5. Flash
Replace the serial port with yours:

```bash
idf.py -p COM5 flash monitor
```

or on Linux:

```bash
idf.py -p /dev/ttyACM0 flash monitor
```

## Notes

- This repo uses the **official Waveshare BSP** rather than hardcoding panel/touch pinouts.
- The board BSP already initializes the display and LVGL.
- The `bsp_touch.c` wrapper is intentionally thin because touch comes in through the BSP path.
- `bsp_audio.c` is currently a placeholder so you can get display/touch/cloud working first.

## Recommended next steps

1. confirm display boots
2. confirm touch works with the BSP example path
3. replace public MQTT broker with your own broker or AWS IoT
4. add audio init and PCM capture
5. integrate wake word using ESP-SR

## Important honesty note

This repo is designed to be a **strong starter**, but I could not run a real build inside this environment because the sandbox cannot download ESP-IDF component dependencies from the internet. So the structure and code are prepared around the official BSP, but your first local build is the real validation step.
