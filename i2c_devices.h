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

/* I2C address of a PCF8574-style LCD1602 backpack, commonly 0x27. */
#define LCD_ADDRESS 0x27

void i2c_devices_init(void);
esp_err_t mpu6050_wake(void);
esp_err_t mpu6050_read(uint8_t data[14]);

/* Initialize the LCD1602 using the HD44780 4-bit startup sequence. */
void lcd1602_init(void);

/* Clear every character and return the cursor to row 0, column 0. */
void lcd1602_clear(void);

/* Move the cursor: row is 0 (top) or 1 (bottom), column is 0-15. */
void lcd1602_set_cursor(uint8_t column, uint8_t row);

/* Print a null-terminated string at the current cursor position. */
void lcd1602_print(const char *text);

#endif // I2C_DEVICES_H
