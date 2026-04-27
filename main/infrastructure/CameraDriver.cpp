#include "CameraDriver.h"

#include "esp_camera.h"
#include "esp_log.h"

static const char* TAG = "CameraDriver";

// CAMERA_MODEL_AI_THINKER pin definitions
#define CAM_PIN_PWDN    32
#define CAM_PIN_RESET   -1
#define CAM_PIN_XCLK     0
#define CAM_PIN_SIOD    26
#define CAM_PIN_SIOC    27
#define CAM_PIN_D7      35
#define CAM_PIN_D6      34
#define CAM_PIN_D5      39
#define CAM_PIN_D4      36
#define CAM_PIN_D3      21
#define CAM_PIN_D2      19
#define CAM_PIN_D1      18
#define CAM_PIN_D0       5
#define CAM_PIN_VSYNC   25
#define CAM_PIN_HREF    23
#define CAM_PIN_PCLK    22

namespace infra {

bool CameraDriver::init() {
    camera_config_t config = {};

    config.pin_pwdn     = CAM_PIN_PWDN;
    config.pin_reset    = CAM_PIN_RESET;
    config.pin_xclk     = CAM_PIN_XCLK;
    config.pin_sccb_sda = CAM_PIN_SIOD;
    config.pin_sccb_scl = CAM_PIN_SIOC;

    config.pin_d7    = CAM_PIN_D7;
    config.pin_d6    = CAM_PIN_D6;
    config.pin_d5    = CAM_PIN_D5;
    config.pin_d4    = CAM_PIN_D4;
    config.pin_d3    = CAM_PIN_D3;
    config.pin_d2    = CAM_PIN_D2;
    config.pin_d1    = CAM_PIN_D1;
    config.pin_d0    = CAM_PIN_D0;

    config.pin_vsync = CAM_PIN_VSYNC;
    config.pin_href  = CAM_PIN_HREF;
    config.pin_pclk  = CAM_PIN_PCLK;

    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_RGB565;
    config.frame_size   = FRAMESIZE_QVGA;
    config.fb_count     = 1;
    config.fb_location  = CAMERA_FB_IN_PSRAM;
    config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed: 0x%x", err);
        return false;
    }

    return true;
}

camera_fb_t* CameraDriver::captureFrame() {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        ESP_LOGE(TAG, "Frame capture failed");
        return nullptr;
    }
    return fb;
}

void CameraDriver::returnFrame(camera_fb_t* fb) {
    esp_camera_fb_return(fb);
}

} // namespace infra
