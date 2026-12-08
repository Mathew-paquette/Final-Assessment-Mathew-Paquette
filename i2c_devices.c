/**
 * @file i2c_devices.c
 * @brief I2C drivers for the MPU-6050 sensor and LCD1602 display.
 *
 * This module configures ESP32-S3 I2C on GPIO 37 (SCL) and GPIO 38
 * (SDA). It provides functions to wake and read the MPU-6050 and initialize
 * and control an I2C-connected LCD1602 display.
 */

#include "i2c_devices.h"
#include "driver/i2c.h"
#include "freertos/task.h"

#define I2C_PORT I2C_NUM_0
#define WAIT_TIME 100

#define LCD_BACKLIGHT 0x08
#define LCD_ENABLE 0x04
#define LCD_COMMAND 0x00
#define LCD_DATA 0x01

/*
 * i2c_devices_init
 * Configures I2C port 0 as a master on GPIO 37 and GPIO 38, enables pull-ups,
 * sets the 100 kHz clock speed, and installs the ESP-IDF I2C driver.
 */
void i2c_devices_init(void)
{
    i2c_config_t config = {0};

    config.mode = I2C_MODE_MASTER;
    config.sda_io_num = I2C_SDA_GPIO;
    config.scl_io_num = I2C_SCL_GPIO;
    config.sda_pullup_en = GPIO_PULLUP_ENABLE;
    config.scl_pullup_en = GPIO_PULLUP_ENABLE;
    config.master.clk_speed = I2C_SPEED;

    i2c_param_config(I2C_PORT, &config);
    i2c_driver_install(I2C_PORT, I2C_MODE_MASTER, 0, 0, 0);
}

/*
 * mpu6050_wake
 * Writes 0x00 to the MPU-6050 PWR_MGMT_1 register at address 0x6B to
 * take the sensor out of sleep mode and make sensor readings available.
 */
esp_err_t mpu6050_wake(void)
{
    uint8_t message[2] = {0x6B, 0x00};

    return i2c_master_write_to_device(I2C_PORT, MPU6050_ADDRESS,
                                      message, 2,
                                      pdMS_TO_TICKS(WAIT_TIME));
}

/*
 * mpu6050_read
 * Reads 14 sensor data bytes beginning at the MPU-6050 ACCEL_XOUT_H
 * register (0x3B), covering acceleration, temperature, and gyroscope values.
 */
esp_err_t mpu6050_read(uint8_t data[14])
{
    uint8_t first_register = 0x3B;

    return i2c_master_write_read_device(I2C_PORT, MPU6050_ADDRESS,
                                        &first_register, 1,
                                        data, 14,
                                        pdMS_TO_TICKS(WAIT_TIME));
}

/*
 * lcd_send_byte
 * Sends one command or data byte to the LCD1602 I2C backpack.
 */
static void lcd_send_byte(uint8_t byte)
{
    i2c_master_write_to_device(I2C_PORT, LCD_ADDRESS,
                                &byte, 1,
                                pdMS_TO_TICKS(WAIT_TIME));
}

/*
 * lcd_send_four_bits
 * Sends the upper or lower four LCD data bits and creates the enable
 * pulse required for the LCD1602 4-bit interface to latch the byte.
 */
static void lcd_send_four_bits(uint8_t four_bits, uint8_t mode)
{
    uint8_t byte = (four_bits & 0x0F) << 4;
    byte = byte | mode | LCD_BACKLIGHT;

    lcd_send_byte(byte | LCD_ENABLE);
    esp_rom_delay_us(1);

    lcd_send_byte(byte);
    esp_rom_delay_us(50);
}

/*
 * lcd_send
 * Sends a complete command or character byte to the LCD1602 by splitting
 * it into a high nibble followed by a low nibble.
 */
static void lcd_send(uint8_t byte, uint8_t mode)
{
    lcd_send_four_bits(byte >> 4, mode);
    lcd_send_four_bits(byte, mode);
}

/*
 * lcd1602_init
 * Initializes the LCD1602 over I2C using the HD44780 4-bit startup sequence,
 * enables a two-line display, turns the display on, and clears old text.
 */
void lcd1602_init(void)
{
    vTaskDelay(pdMS_TO_TICKS(50));

    lcd_send_four_bits(0x03, LCD_COMMAND);
    vTaskDelay(pdMS_TO_TICKS(5));

    lcd_send_four_bits(0x03, LCD_COMMAND);
    esp_rom_delay_us(150);

    lcd_send_four_bits(0x03, LCD_COMMAND);
    lcd_send_four_bits(0x02, LCD_COMMAND);

    lcd_send(0x28, LCD_COMMAND);
    lcd_send(0x0C, LCD_COMMAND);
    lcd_send(0x06, LCD_COMMAND);

    lcd1602_clear();
}

/*
 * lcd1602_clear
 * Sends the LCD clear-display command and waits briefly for it to complete.
 */
void lcd1602_clear(void)
{
    lcd_send(0x01, LCD_COMMAND);
    vTaskDelay(pdMS_TO_TICKS(2));
}

/*
 * lcd1602_set_cursor
 * Moves the LCD1602 cursor to the selected column on row 0 or row 1.
 */
void lcd1602_set_cursor(uint8_t column, uint8_t row)
{
    uint8_t address;

    if (row == 0) {
        address = 0x00;
    } else {
        address = 0x40;
    }

    lcd_send(0x80 | address | column, LCD_COMMAND);
}

/*
 * lcd1602_print
 * Sends each character in a null-terminated string to the LCD1602 as data,
 * allowing text to appear at the current cursor position.
 */
void lcd1602_print(const char *text)
{
    int i = 0;

    while (text[i] != '\0') {
        lcd_send(text[i], LCD_DATA);
        i++;
    }
}
