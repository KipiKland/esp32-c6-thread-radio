idf_component_register(
    SRCS "esp_ot_rcp.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES
        openthread
        nvs_flash
        esp_event
        vfs
        esp_driver_usb_serial_jtag
        esp_driver_uart
)