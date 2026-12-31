idf_component_register(
  SRCS "main.cpp" "camera.cpp"
  REQUIRES esp_driver_usb_serial_jtag esp_psram esp_timer)
