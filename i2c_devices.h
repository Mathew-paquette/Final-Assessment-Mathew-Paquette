/**
 * @file i2c_devices.h
 * @brief Public interface for I2C sensor and LCD1602 functions.
 */

#ifndef I2C_DEVICES_H
#define I2C_DEVICES_H

#include "esp_err.h"
#include <stdint.h>

#define I2C_SDA_GPIO 38
#define I2C_SCL_GPIO 37
#define I2C_SPEED 100000

#define MPU6050_ADDRESS 0x68
#define LCD_ADDRESS 0x27

void i2c_devices_init(void);
esp_err_t mpu6050_wake(void);
esp_err_t mpu6050_read(uint8_t data[14]);
void lcd1602_init(void);
void lcd1602_clear(void);
void lcd1602_set_cursor(uint8_t column, uint8_t row);
void lcd1602_print(const char *text);

#endif // I2C_DEVICES_H
