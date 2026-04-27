# SafeRide Helmet — Requirements (EARS Format)
Phase 2 · 2026-04-26

## Scope
ESP32-CAM solo. TFLite Micro on-device. No servidor externo.

---

## REQ-01 · Detección de Baches (Road Hazard)

**R01.1** When camera captures a frame, the system shall run TFLite pothole classifier within 500ms.

**R01.2** When pothole confidence ≥ 0.80, the system shall trigger buzzer alert for 300ms.

**R01.3** When pothole confidence ≥ 0.80, the system shall activate RED LED for 1000ms.

**R01.4** If inference time exceeds 600ms, the system shall skip frame and log overflow counter.

---

## REQ-02 · Detección de Personas (Theft Risk)

**R02.1** When camera captures a frame, the system shall run TFLite person detection model within 500ms.

**R02.2** When person detected with confidence ≥ 0.75 AND device is stationary (no motion), the system shall trigger double-buzz alert pattern.

**R02.3** While person detection alert active, the system shall blink YELLOW LED at 2Hz.

**R02.4** If person detected confidence < 0.75, the system shall suppress alert and continue sampling.

---

## REQ-03 · Detección de Baja Visibilidad

**R03.1** When mean frame brightness < 40 (0–255 scale), the system shall activate WHITE LED warning.

**R03.2** While low visibility condition active, the system shall reduce inference rate to 1 fps to conserve power.

**R03.3** When mean frame brightness ≥ 40, the system shall deactivate WHITE LED warning.

---

## REQ-04 · Captura y Preprocesamiento

**R04.1** The system shall capture frames at QVGA resolution (320×240) via OV2640.

**R04.2** The system shall resize and convert frames to 96×96 grayscale before TFLite inference.

**R04.3** The system shall process frames at minimum 2 fps under normal conditions.

**R04.4** If PSRAM allocation fails at boot, the system shall halt and signal ERROR via LED blink (5× rapid).

---

## REQ-05 · Rendimiento y Recursos

**R05.1** The system shall keep TFLite model size ≤ 300KB flash.

**R05.2** The system shall keep peak RAM usage (arena + frame buffer) ≤ 200KB.

**R05.3** The system shall use INT8 quantized models only.

**R05.4** If free heap drops below 20KB, the system shall disable person detection and log warning.

---

## REQ-06 · Arranque y Confiabilidad

**R06.1** The system shall complete boot + model load within 3 seconds.

**R06.2** If model load fails, the system shall enter safe mode (LED only, no inference).

**R06.3** The system shall use watchdog timer (WDT) with 5s timeout to recover from inference hang.

---

## Componentes Físicos Asumidos

| Componente | Pin ESP32-CAM | Notas |
|-----------|--------------|-------|
| Buzzer pasivo | GPIO 12 | PWM |
| LED Rojo (bache) | GPIO 13 | Digital |
| LED Amarillo (persona) | GPIO 2 | Digital (built-in OK) |
| LED Blanco (visibilidad) | GPIO 14 | Digital |
| OV2640 | CAMERA_MODEL_AI_THINKER | Default pins |

---

## Fuera de Scope (prototipo v1)

- BLE / WiFi alertas
- Almacenamiento SD de eventos
- Entrenamiento on-device
- Detección comportamiento agresivo
- GPS
