#pragma once

#include <cstdint>
#include <cstddef>

#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/schema/schema_generated.h"

namespace infra {

constexpr size_t TFLITE_ARENA_SIZE = 120 * 1024;  // 120KB in PSRAM

class TFLiteRunner {
public:
    bool init();   // allocate arena in PSRAM
    bool loadModel(const uint8_t* model_data, size_t len);
    // Returns false if inference > 600ms or error
    bool runInference(const int8_t* input, size_t input_len,
                      int8_t* output, size_t output_len);

private:
    uint8_t* arena_ = nullptr;
    const tflite::Model* model_ = nullptr;
    tflite::MicroInterpreter* interpreter_ = nullptr;
    tflite::MicroMutableOpResolver<8> resolver_;
    bool ready_ = false;
};

} // namespace infra
