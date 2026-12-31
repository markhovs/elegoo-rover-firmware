// Milestone 0: proves that we can build, flash and read the camera board.
// It speaks only when asked: '?' sends a status line, and 's' sends one JPEG as
// a line "snapshot bytes=N crc=XXXX*XXXX", then N raw bytes.
#include <crc16.h>
#include <driver/usb_serial_jtag.h>
#include <driver/usb_serial_jtag_vfs.h>
#include <esp_camera.h>
#include <esp_chip_info.h>
#include <esp_log.h>
#include <esp_psram.h>
#include <esp_rom_sys.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <inttypes.h>
#include <line.h>
#include <stdio.h>
#include <string.h>

#include "camera.h"

namespace {

constexpr TickType_t kWriteTimeout = pdMS_TO_TICKS(1000);
constexpr size_t kLineSize = 160;

// Gives up when nobody is reading, so the program never hangs on USB.
bool sendBytes(const uint8_t *data, size_t length) {
  while (length > 0) {
    const size_t chunk = length < 1024 ? length : 1024;
    const int sent = usb_serial_jtag_write_bytes(data, chunk, kWriteTimeout);
    if (sent <= 0) return false;
    data += sent;
    length -= static_cast<size_t>(sent);
  }
  return true;
}

bool sendLine(char (&line)[kLineSize]) {
  if (!rover::sealLine(line, sizeof line - 1)) return false;
  strcat(line, "\n");
  return sendBytes(reinterpret_cast<const uint8_t *>(line), strlen(line));
}

void sendStatus(esp_err_t camera) {
  esp_chip_info_t chip;
  esp_chip_info(&chip);
  char fault[16];
  snprintf(fault, sizeof fault, "0x%x", static_cast<unsigned>(camera));
  char line[kLineSize];
  snprintf(line, sizeof line,
           "rover-camera version=0.1.0 uptime_ms=%" PRId64
           " chip=%s revision=%u psram_bytes=%u camera=%s",
           esp_timer_get_time() / 1000, CONFIG_IDF_TARGET, static_cast<unsigned>(chip.revision),
           static_cast<unsigned>(esp_psram_is_initialized() ? esp_psram_get_size() : 0),
           camera == ESP_OK ? "ok" : fault);
  sendLine(line);
}

void sendSnapshot(esp_err_t camera) {
  char line[kLineSize];
  camera_fb_t *frame = camera == ESP_OK ? esp_camera_fb_get() : nullptr;
  if (frame == nullptr) {
    snprintf(line, sizeof line, "snapshot error=%s", camera == ESP_OK ? "no_frame" : "no_camera");
    sendLine(line);
    return;
  }
  snprintf(line, sizeof line, "snapshot bytes=%u crc=%04X", static_cast<unsigned>(frame->len),
           static_cast<unsigned>(rover::crc16(frame->buf, frame->len)));
  if (sendLine(line)) sendBytes(frame->buf, frame->len);
  esp_camera_fb_return(frame);
}

}  // namespace

extern "C" void app_main() {
  usb_serial_jtag_driver_config_t usb = {.tx_buffer_size = 4096, .rx_buffer_size = 256};
  ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
  usb_serial_jtag_vfs_use_driver();

  const esp_err_t camera = startCamera();
  // From here on the port carries only our lines and pictures: no log messages, and no
  // direct ROM prints, which the camera driver uses for its own warnings.
  esp_log_level_set("*", ESP_LOG_NONE);
  esp_rom_install_channel_putc(1, nullptr);
  esp_rom_install_channel_putc(2, nullptr);

  while (true) {
    uint8_t command = 0;
    if (usb_serial_jtag_read_bytes(&command, 1, portMAX_DELAY) != 1) continue;
    if (command == '?') {
      sendStatus(camera);
    } else if (command == 's') {
      sendSnapshot(camera);
    }
  }
}
