#pragma once

#include "esp_camera.h"

namespace infra {

class CameraDriver {
public:
    bool init();                          // returns false on failure
    camera_fb_t* captureFrame();          // returns nullptr on failure
    void returnFrame(camera_fb_t* fb);
};

} // namespace infra
