/**
 * @file main.c
 * @brief Main application for PIN entry and MPU-6050 sensor display.
 *
 * This program initializes the keypad, RGB LED, LCD1602, I2C bus, and
 * MPU-6050. It waits for a valid four-digit PIN, then displays accelerometer,
 * gyroscope, and temperature readings for three seconds each.
 *
 * @hardware ESP32-S3-DevKitC-1, MPU-6050, LCD1602, 4x4 keypad, RGB LED
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "i2c_devices.h"
#include "io_hal.h"

#include <stdio.h>
#include <string.h>

#define PASSWORD "1234"

/*
 * show_password_screen
 * Clears the LCD and displays the PIN-entry title on the first line,
 * then sets the RGB LED to blue while the system waits for a PIN.
 */
static void show_password_screen(void)
{
    lcd1602_clear();
    lcd1602_set_cursor(0, 0);
    lcd1602_print("Enter PIN:");
    lcd1602_set_cursor(0, 1);
    rgb_blue();
}

/*
 * show_password
 * Displays one asterisk for each entered PIN digit and a blank for each
 * remaining digit position on the second row of the LCD1602.
 */
static void show_password(char password[])
{
    lcd1602_set_cursor(0, 1);

    for (int i = 0; i < 4; i++) {
        if (password[i] != '\0') {
            lcd1602_print("*");
        } else {
            lcd1602_print(" ");
        }
    }
}

/*
 * show_sensor_data
 * Reads the MPU-6050, converts raw acceleration, temperature, and gyroscope
 * values into physical units, and displays each sensor measurement on the LCD.
 */
static void show_sensor_data(void)
{
    uint8_t data[14];
    esp_err_t result = mpu6050_read(data);

    if (result != ESP_OK) {
        lcd1602_clear();
        lcd1602_set_cursor(0, 0);
        lcd1602_print("Sensor Error");
        printf("Sensor read error\n");
        vTaskDelay(pdMS_TO_TICKS(3000));
        return;
    }

    int16_t ax = (data[0] << 8) | data[1];
    int16_t ay = (data[2] << 8) | data[3];
    int16_t az = (data[4] << 8) | data[5];

    int16_t temperature = (data[6] << 8) | data[7];

    int16_t gx = (data[8] << 8) | data[9];
    int16_t gy = (data[10] << 8) | data[11];
    int16_t gz = (data[12] << 8) | data[13];

    float x_g = ax / 16384.0;
    float y_g = ay / 16384.0;
    float z_g = az / 16384.0;

    float gx_dps = gx / 131.0;
    float gy_dps = gy / 131.0;
    float gz_dps = gz / 131.0;

    float temperature_c = (temperature / 340.0) + 36.53;

    char line[17];

    printf("Acceleration: X %.2f g, Y %.2f g, Z %.2f g\n",
           x_g, y_g, z_g);

    lcd1602_clear();
    lcd1602_set_cursor(0, 0);
    snprintf(line, sizeof(line), "ACC X%.1f Y%.1f", x_g, y_g);
    lcd1602_print(line);

    lcd1602_set_cursor(0, 1);
    snprintf(line, sizeof(line), "Z%.1f g", z_g);
    lcd1602_print(line);

    vTaskDelay(pdMS_TO_TICKS(3000));

    printf("Gyroscope: X %.2f, Y %.2f, Z %.2f degrees/second\n",
           gx_dps, gy_dps, gz_dps);

    lcd1602_clear();
    lcd1602_set_cursor(0, 0);
    snprintf(line, sizeof(line), "GYRO X%.0f Y%.0f", gx_dps, gy_dps);
    lcd1602_print(line);

    lcd1602_set_cursor(0, 1);
    snprintf(line, sizeof(line), "Z%.0f dps", gz_dps);
    lcd1602_print(line);

    vTaskDelay(pdMS_TO_TICKS(3000));

    printf("Temperature: %.2f C\n", temperature_c);

    lcd1602_clear();
    lcd1602_set_cursor(0, 0);
    lcd1602_print("Temperature");

    lcd1602_set_cursor(0, 1);
    snprintf(line, sizeof(line), "%.2f C", temperature_c);
    lcd1602_print(line);

    vTaskDelay(pdMS_TO_TICKS(3000));
}

/*
 * password_loop
 * Receives keypad input, stores up to four PIN digits, supports deleting or
 * clearing the PIN, checks the entered password, and displays the appropriate
 * success or denial result.
 */
static void password_loop(void)
{
    char password[5] = "";
    int length = 0;

    show_password_screen();

    while (1) {
        char key = keypad_scan();

        if (key >= '0' && key <= '9') {
            if (length < 4) {
                password[length] = key;
                length++;
                password[length] = '\0';
                show_password(password);
            }
        }

        if (key == '*') {
            if (length > 0) {
                length--;
                password[length] = '\0';
                show_password(password);
            }
        }

        if (key == '#') {
            length = 0;
            password[0] = '\0';
            show_password_screen();
        }

        if (length == 4) {
            vTaskDelay(pdMS_TO_TICKS(250));

            if (strcmp(password, PASSWORD) == 0) {
                lcd1602_clear();
                lcd1602_set_cursor(0, 0);
                lcd1602_print("ACCESS GRANTED");
                printf("ACCESS GRANTED\n");

                rgb_green();
                vTaskDelay(pdMS_TO_TICKS(1000));
                show_sensor_data();
            } else {
                lcd1602_clear();
                lcd1602_set_cursor(0, 0);
                lcd1602_print("Access Denied!");
                printf("Access Denied\n");

                rgb_red();
                vTaskDelay(pdMS_TO_TICKS(2000));
            }

            length = 0;
            password[0] = '\0';
            show_password_screen();
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/*
 * app_main
 * Initializes all hardware modules and peripherals, wakes the MPU-6050,
 * shows a startup message, and starts the continuous PIN-entry loop.
 */
void app_main(void)
{
    io_hal_init();
    i2c_devices_init();
    lcd1602_init();

    lcd1602_clear();
    lcd1602_set_cursor(0, 0);
    lcd1602_print("System Starting");
    rgb_blue();

    esp_err_t result = mpu6050_wake();

    if (result != ESP_OK) {
        printf("MPU-6050 wake failed\n");
    }

    vTaskDelay(pdMS_TO_TICKS(800));
    password_loop();
}
