# SafeRide Helmet

On-device AI safety system for cyclists. ESP32-CAM with TFLite Micro — no cloud, no server.

## Features

| Detection | Trigger | Alert |
|-----------|---------|-------|
| Pothole (≥0.80) | Frame inference | RED LED 1s + buzz 300ms |
| Person nearby (≥0.75) + stationary | Frame inference | YELLOW blink 2Hz + double-buzz |
| Low visibility (brightness < 40) | Frame brightness | WHITE LED on + 1fps mode |

## Hardware

| Component | Pin |
|-----------|-----|
| OV2640 camera | AI Thinker default |
| Buzzer (passive) | GPIO 12 (PWM) |
| LED Red | GPIO 13 |
| LED Yellow | GPIO 2 |
| LED White | GPIO 14 |

## Architecture

Clean Architecture on a single ESP32-CAM:

```
Presentation  AlertStateMachine
Application   DetectionOrchestrator → PotholeDetector / PersonDetector
Infrastructure TFLiteRunner · CameraDriver · FramePreprocessor · GPIODriver
Domain        HazardEvent · HazardType
```

**Time-mux inference:** models alternate per frame (pothole → person → pothole…) to sustain ~2fps on a single core.

## Requirements

- ESP-IDF v5.2+
- Python 3.10+ (for IDF tools)
- Real model files (see below)

## Quick Start

```bash
# 1. Source ESP-IDF
. $IDF_PATH/export.sh

# 2. Install managed components (tflite-micro, esp32-camera)
idf.py update-dependencies

# 3. Add real models (stubs ship for compilation only)
#    Person model: copy from tflite-micro examples
cp $IDF_PATH/../tflite-micro/tensorflow/lite/micro/examples/person_detection/person_detect_model_data.cc \
   main/models/person_model.cc

#    Pothole model: convert trained .tflite → .cc
xxd -i pothole_model.tflite > main/models/pothole_model.cc
# Edit the generated file to rename arrays to g_pothole_model_data / g_pothole_model_data_len

# 4. Create custom partition table
cp partitions.csv.example partitions.csv   # see Partitions section

# 5. Build & flash
idf.py -p /dev/ttyUSB0 flash monitor
```

## Partitions

Custom `partitions.csv` required (models use ~540KB flash):

```csv
# Name,   Type, SubType, Offset,   Size,  Flags
nvs,      data, nvs,     0x9000,   0x6000,
phy_init, data, phy,     0xf000,   0x1000,
factory,  app,  factory, 0x10000,  0x300000,
storage,  data, spiffs,  0x310000, 0xF0000,
```

## Models

| Model | Arch | Input | Size | Source |
|-------|------|-------|------|--------|
| Person detector | TFLite reference | [1,96,96,1] INT8 | ~250KB | tflite-micro/examples/person_detection |
| Pothole classifier | MobileNetV1 α=0.25 | [1,96,96,1] INT8 | ~90KB | Train on RDD2022 (D10/D20 classes) |

**Stubs ship in repo** — compile-safe placeholders. Replace before flashing.

## Resource Budget

| Resource | Used | Limit |
|----------|------|-------|
| Flash (models) | ~340KB | 300KB each ✓ |
| PSRAM (frame buf + arena) | ~270KB | 4MB ✓ |
| SRAM (frame 96×96 + stack) | ~109KB | 520KB ✓ |
| Inference latency | ≤500ms/model | 600ms timeout |
| Boot time | ≤3s | REQ-06.1 |

## Tests

```bash
idf.py -T test/test_alert_state_machine -p /dev/ttyUSB0 flash monitor
idf.py -T test/test_pothole_detector    -p /dev/ttyUSB0 flash monitor
idf.py -T test/test_person_detector     -p /dev/ttyUSB0 flash monitor
```

## Out of Scope (v1)

BLE/WiFi alerts · SD card logging · on-device training · GPS · aggressive behavior detection

## License

MIT
