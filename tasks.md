# SafeRide Helmet — Task List
Phase 4 · 2026-04-27

Status: [ ] pending | [x] done | [~] in-progress

---

## BLOCK 0 — Project Scaffold

- [ ] **T00** Create ESP-IDF project structure (CMakeLists.txt root + sdkconfig.defaults)
- [ ] **T01** Create `main/CMakeLists.txt` with all source files registered
- [ ] **T02** Add `tflite-micro` as ESP-IDF managed component (`idf_component.yml`)
- [ ] **T03** Add `esp32-camera` as ESP-IDF managed component

---

## BLOCK 1 — Domain Layer

- [ ] **T10** Create `domain/HazardType.h` — enum `HazardType { POTHOLE, PERSON, LOW_VIS }`
- [ ] **T11** Create `domain/HazardEvent.h` — struct `{ HazardType type; float confidence; uint32_t timestamp_ms; }`

---

## BLOCK 2 — Infrastructure Layer

- [ ] **T20** Create `infrastructure/GPIODriver.h/cpp`
  - `init()`, `setLed(pin, on)`, `buzzPattern(pattern_ms[])`
  - Pins: RED=13, YELLOW=2, WHITE=14, BUZZER=12
- [ ] **T21** Create `infrastructure/CameraDriver.h/cpp`
  - `init()` → OV2640 AI_THINKER config
  - `captureFrame()` → `camera_fb_t*`
  - `returnFrame(fb)`
- [ ] **T22** Create `infrastructure/FramePreprocessor.h/cpp`
  - `process(camera_fb_t*, int8_t* out_96x96)` 
  - Steps: center-crop 240×240 → resize 96×96 → RGB565→gray → normalize INT8
  - `computeMeanBrightness(camera_fb_t*)` → `float`
- [ ] **T23** Create `infrastructure/TFLiteRunner.h/cpp`
  - Shared arena 120KB in PSRAM
  - `loadModel(const uint8_t* model_data, size_t len)`
  - `runInference(const int8_t* input, int8_t* output, size_t out_len)` → `bool`
  - Returns false if >600ms

---

## BLOCK 3 — Models

- [ ] **T30** Add person detection model: copy `person_detect_model_data.cc` from tflite-micro examples → `models/person_model.cc`
- [ ] **T31** Add placeholder pothole model: generate stub `models/pothole_model.cc` (random INT8 output, 90KB budget) for compile-time testing

---

## BLOCK 4 — Application Layer

- [ ] **T40** Create `application/PotholeDetector.h/cpp`
  - `detect(const int8_t* frame)` → `HazardEvent`
  - Threshold: confidence ≥ 0.80
  - Uses `TFLiteRunner`
- [ ] **T41** Create `application/PersonDetector.h/cpp`
  - `detect(const int8_t* frame, bool is_stationary)` → `HazardEvent`
  - Threshold: confidence ≥ 0.75
  - Uses `TFLiteRunner`
- [ ] **T42** Create `application/DetectionOrchestrator.h/cpp`
  - Frame counter % 2 mux → dispatch to PotholeDetector or PersonDetector
  - `brightness_check()` → LOW_VIS event if mean < 40
  - `step()` → `HazardEvent` (called from main loop task)

---

## BLOCK 5 — Presentation Layer

- [ ] **T50** Create `presentation/AlertStateMachine.h/cpp`
  - States: IDLE, POTHOLE_ALERT, PERSON_ALERT, LOW_VIS (overlay-capable)
  - `handle(HazardEvent)` → calls GPIODriver
  - Timers: POTHOLE 1000ms, PERSON 2000ms (double-buzz), YELLOW blink 2Hz
  - LOW_VIS can overlap other states

---

## BLOCK 6 — Entry Point

- [ ] **T60** Create `main/main.cpp`
  - Boot sequence: init GPIO → init Camera → load models → start WDT(5s)
  - FreeRTOS task: `detection_task` (pinned core 0, stack 8KB)
  - PSRAM check: if alloc fails → ERROR blink 5× rapid → halt
  - Boot must complete ≤ 3s (REQ-06.1)

---

## BLOCK 7 — Tests

- [ ] **T70** `test/test_alert_state_machine.cpp`
  - Success: IDLE + pothole(0.85) → POTHOLE_ALERT + RED LED on
  - Failure: pothole(0.70) → IDLE (below threshold)
  - Security: rapid events do not stack duplicate alerts
- [ ] **T71** `test/test_pothole_detector.cpp`
  - Success: stub model output → HazardEvent.type == POTHOLE
  - Failure: low confidence output → no event emitted
  - Security: null frame input → no crash
- [ ] **T72** `test/test_person_detector.cpp`
  - Success: person model output ≥ 0.75 + stationary → PERSON alert
  - Failure: person detected but moving → no alert
  - Security: inference timeout (>600ms) → returns false, no alert

---

## Dependency Order

```
T00-T03 (scaffold)
    └── T10-T11 (domain)
            └── T20-T23 (infra)
                    ├── T30-T31 (models)
                    └── T40-T42 (application)
                            └── T50 (presentation)
                                    └── T60 (main)
                                            └── T70-T72 (tests)
```

---

## Acceptance Criteria

- All tests pass (T70-T72)
- Flash usage ≤ 4MB, model flash ≤ 300KB each
- Peak RAM (arena + frame buf) ≤ 200KB SRAM
- Inference ≤ 500ms per model
- Boot ≤ 3s
