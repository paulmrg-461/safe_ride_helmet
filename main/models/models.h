#pragma once
#include <cstdint>

// Person detection model (MobileNetV1, INT8, ~250 KB)
// Source: tflite-micro person_detection example
extern const unsigned char g_person_detect_model_data[];
extern const unsigned int  g_person_detect_model_data_len;

// Pothole classifier model (MobileNetV1 alpha=0.25, INT8, ~90 KB)
// Trained on RDD2022 dataset (D10/D20 classes)
extern const unsigned char g_pothole_model_data[];
extern const unsigned int  g_pothole_model_data_len;
