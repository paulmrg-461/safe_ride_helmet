#include "TFLiteRunner.h"

#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"

static const char* TAG = "TFLiteRunner";

constexpr int64_t INFERENCE_TIMEOUT_US = 600000;  // 600ms

namespace infra {

bool TFLiteRunner::init() {
    arena_ = static_cast<uint8_t*>(
        heap_caps_malloc(TFLITE_ARENA_SIZE, MALLOC_CAP_SPIRAM));
    if (arena_ == nullptr) {
        ESP_LOGE(TAG, "Failed to allocate %u bytes in PSRAM", TFLITE_ARENA_SIZE);
        return false;
    }
    ESP_LOGI(TAG, "Arena allocated: %u bytes in PSRAM", TFLITE_ARENA_SIZE);
    return true;
}

bool TFLiteRunner::loadModel(const uint8_t* model_data, size_t len) {
    (void)len;
    model_ = tflite::GetModel(model_data);
    if (model_->version() != TFLITE_SCHEMA_VERSION) {
        ESP_LOGE(TAG, "Model schema mismatch: got %lu, expected %d",
                 model_->version(), TFLITE_SCHEMA_VERSION);
        return false;
    }

    resolver_.AddDepthwiseConv2D();
    resolver_.AddConv2D();
    resolver_.AddAveragePool2D();
    resolver_.AddReshape();
    resolver_.AddSoftmax();
    resolver_.AddFullyConnected();
    resolver_.AddDequantize();
    resolver_.AddQuantize();

    static tflite::MicroInterpreter static_interpreter(
        model_, resolver_, arena_, TFLITE_ARENA_SIZE);
    interpreter_ = &static_interpreter;

    if (interpreter_->AllocateTensors() != kTfLiteOk) {
        ESP_LOGE(TAG, "AllocateTensors failed");
        return false;
    }

    ready_ = true;
    ESP_LOGI(TAG, "Model loaded. Arena used: %u bytes",
             interpreter_->arena_used_bytes());
    return true;
}

bool TFLiteRunner::runInference(const int8_t* input, size_t input_len,
                                int8_t* output, size_t output_len) {
    if (!ready_) {
        ESP_LOGE(TAG, "Runner not ready — call init() and loadModel() first");
        return false;
    }

    TfLiteTensor* input_tensor = interpreter_->input(0);
    if (input_tensor->bytes < input_len) {
        ESP_LOGE(TAG, "Input size mismatch: tensor=%u, provided=%u",
                 input_tensor->bytes, input_len);
        return false;
    }
    memcpy(input_tensor->data.int8, input, input_len);

    int64_t t_start = esp_timer_get_time();

    if (interpreter_->Invoke() != kTfLiteOk) {
        ESP_LOGE(TAG, "Invoke failed");
        return false;
    }

    int64_t elapsed_us = esp_timer_get_time() - t_start;
    if (elapsed_us > INFERENCE_TIMEOUT_US) {
        ESP_LOGE(TAG, "Inference timeout: %lld us (limit %lld us)",
                 elapsed_us, INFERENCE_TIMEOUT_US);
        return false;
    }

    TfLiteTensor* output_tensor = interpreter_->output(0);
    if (output_tensor->bytes < output_len) {
        ESP_LOGE(TAG, "Output size mismatch: tensor=%u, requested=%u",
                 output_tensor->bytes, output_len);
        return false;
    }
    memcpy(output, output_tensor->data.int8, output_len);

    ESP_LOGD(TAG, "Inference OK in %lld us", elapsed_us);
    return true;
}

} // namespace infra
