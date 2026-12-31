#pragma once

#include <esp_err.h>

// Starts the OV2640 on the ESP32S3-Camera-V1.0 board. Needs PSRAM.
esp_err_t startCamera();
