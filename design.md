# SafeRide Helmet — Design Document
Phase 3 · 2026-04-26

---

## 1. Arquitectura del Sistema

```
┌─────────────────────────────────────────────────────┐
│                   ESP32-CAM                         │
│                                                     │
│  ┌──────────┐    ┌──────────────────────────────┐  │
│  │ OV2640   │───▶│  PRESENTATION LAYER           │  │
│  │ Camera   │    │  AlertStateMachine            │  │
│  └──────────┘    │  (LED + Buzzer controller)    │  │
│                  └──────────────┬─────────────────┘  │
│                                 │ HazardEvent        │
│                  ┌──────────────▼─────────────────┐  │
│                  │  APPLICATION LAYER              │  │
│                  │  DetectionOrchestrator          │  │
│                  │  (frame scheduler + mux)        │  │
│                  └──────┬───────────┬──────────────┘  │
│                         │           │                 │
│               ┌─────────▼──┐  ┌────▼──────────┐     │
│               │  USE CASE  │  │  USE CASE     │     │
│               │  Pothole   │  │  Person       │     │
│               │  Detector  │  │  Detector     │     │
│               └─────────┬──┘  └────┬──────────┘     │
│                         │           │                 │
│                  ┌───────▼───────────▼──────────┐    │
│                  │  INFRASTRUCTURE LAYER         │    │
│                  │  TFLiteRunner (shared arena)  │    │
│                  │  CameraDriver (OV2640)        │    │
│                  │  GPIODriver (LED/Buzzer)      │    │
│                  │  FramePreprocessor            │    │
│                  └──────────────────────────────┘    │
└─────────────────────────────────────────────────────┘
```

---

## 2. Decisión Clave: Time-Multiplexed Inference

**Problema:** Dos modelos secuenciales = ~1000ms/frame → <1fps.

**Solución:** Alternar modelos por frame.

```
Frame N+0 → PotholeDetector
Frame N+1 → PersonDetector
Frame N+2 → PotholeDetector
...
```

**Trade-offs:**

| Opción | Ventaja | Desventaja |
|--------|---------|-----------|
| **Mux (elegida)** | 2fps total, ~500ms/model | Cada hazard detectado cada 2 frames |
| Dos modelos secuenciales | Siempre sincronizado | <1fps, latencia >1s |
| Un modelo multi-clase | 1 inference pass | Más difícil entrenar, peor accuracy |

---

## 3. Diseño de Modelos TFLite

### Model A — Pothole Classifier
```
Input:  [1, 96, 96, 1]  float32 normalizado (0.0–1.0) → INT8
Output: [1, 2]          [prob_smooth, prob_pothole]
Arch:   MobileNetV1 alpha=0.25 + GlobalAvgPool + Dense(2)
Size:   ~90KB flash (INT8)
Arena:  ~80KB RAM
Dataset: RDD2022 (Road Damage Dataset 2022) — clase D10/D20
```

### Model B — Person Detector
```
Input:  [1, 96, 96, 1]  INT8
Output: [1, 2]          [prob_no_person, prob_person]
Arch:   TFLite person detection reference model (Google)
Size:   ~250KB flash (INT8)
Arena:  ~100KB RAM
Fuente: tensorflow/tflite-micro/examples/person_detection
```

---

## 4. Pipeline de Datos

```
OV2640 (QVGA 320×240 RGB565)
    │
    ▼ FramePreprocessor
    ├── crop center → 240×240
    ├── resize → 96×96 (bilinear)
    ├── RGB565 → grayscale (Y channel)
    └── normalize → INT8 [-128, 127]
    │
    ▼ DetectionOrchestrator
    ├── brightness_check() → REQ-03
    └── dispatch(model_A | model_B)  ← frame counter % 2
    │
    ▼ UseCase result
    └── HazardEvent { type, confidence, timestamp_ms }
    │
    ▼ AlertStateMachine
    └── map event → GPIO actions
```

---

## 5. Layout de Memoria

```
Total PSRAM disponible: ~4MB (ESP32-CAM AI Thinker con PSRAM)
Total SRAM interna: ~520KB

Asignación:
┌─────────────────────────────────┬──────────┬────────┐
│ Buffer                          │ Tamaño   │ Mem    │
├─────────────────────────────────┼──────────┼────────┤
│ Frame buffer QVGA (320×240×2)   │ ~150KB   │ PSRAM  │
│ Frame 96×96 grayscale           │ ~9KB     │ SRAM   │
│ TFLite arena (shared)           │ ~120KB   │ PSRAM  │
│ Model A flatbuffer              │ ~90KB    │ Flash  │
│ Model B flatbuffer              │ ~250KB   │ Flash  │
│ FreeRTOS stack + heap           │ ~100KB   │ SRAM   │
└─────────────────────────────────┴──────────┴────────┘

Flash usage: ~340KB modelos + ~200KB firmware = ~540KB / 4MB ✅
```

---

## 6. Máquina de Estados — AlertStateMachine

```
IDLE ──── pothole(≥0.80) ──────▶ POTHOLE_ALERT
  │            ▲                    │ 1000ms
  │            └────────────────────┘
  │
  ├─── person(≥0.75)+stationary ──▶ PERSON_ALERT
  │            ▲                    │ 2000ms
  │            └────────────────────┘
  │
  └─── brightness<40 ────────────▶ LOW_VIS
               ▲                    │ while active
               └────────────────────┘

Estados simultáneos: LOW_VIS puede solapar POTHOLE/PERSON
```

---

## 7. Estructura de Archivos del Proyecto

```
safe_ride_helmet/
├── CMakeLists.txt
├── sdkconfig.defaults
├── main/
│   ├── CMakeLists.txt
│   ├── main.cpp                    ← entry point, init, task spawn
│   │
│   ├── domain/
│   │   ├── HazardEvent.h           ← struct: type, confidence, ts
│   │   └── HazardType.h            ← enum: POTHOLE, PERSON, LOW_VIS
│   │
│   ├── application/
│   │   ├── DetectionOrchestrator.h/cpp  ← mux logic, frame loop
│   │   ├── PotholeDetector.h/cpp        ← use case A
│   │   └── PersonDetector.h/cpp         ← use case B
│   │
│   ├── infrastructure/
│   │   ├── TFLiteRunner.h/cpp      ← shared arena, model load/infer
│   │   ├── CameraDriver.h/cpp      ← OV2640 init, frame capture
│   │   ├── FramePreprocessor.h/cpp ← resize, grayscale, normalize
│   │   └── GPIODriver.h/cpp        ← LED + buzzer control
│   │
│   ├── presentation/
│   │   └── AlertStateMachine.h/cpp ← state machine, GPIO calls
│   │
│   └── models/
│       ├── pothole_model.cc        ← converted via xxd
│       └── person_model.cc         ← TFLite micro person model
│
├── components/
│   └── tflite-micro/               ← TFLite Micro como componente ESP-IDF
│
└── test/
    ├── test_pothole_detector.cpp
    ├── test_person_detector.cpp
    └── test_alert_state_machine.cpp
```

---

## 8. Trade-offs Registrados

| Decisión | Alternativa rechazada | Razón |
|---------|----------------------|-------|
| Time-mux inference | Inferencia paralela | ESP32 single-core real inference, paralelo imposible |
| Arena compartida | Arena separada por modelo | RAM insuficiente para 2 arenas simultáneas |
| Grayscale 96×96 | RGB 96×96 | 3× menos RAM, accuracy suficiente para clasificación |
| MobileNetV1 alpha=0.25 | MobileNetV2 | V2 demasiado grande para <300KB |
| ESP-IDF + CMake | Arduino framework | ESP-IDF da control total de memoria y FreeRTOS tasks |

---

## 9. Dependencias Externas

| Dependencia | Versión | Fuente |
|------------|---------|--------|
| ESP-IDF | v5.2+ | espressif/esp-idf |
| TFLite Micro | latest | tensorflow/tflite-micro |
| esp32-camera | latest | espressif/esp32-camera |
| Person detection model | — | tflite-micro/examples/person_detection |
| RDD2022 dataset | 2022 | IEEE DataPort (entrenamiento offline) |
