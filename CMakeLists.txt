# ESP-IDF component registration for main application source files.
# This component includes application logic, GPIO handling, and I2C devices.

idf_component_register(
    SRCS "main.c" "io_hal.c" "i2c_devices.c"
    INCLUDE_DIRS "."
)
