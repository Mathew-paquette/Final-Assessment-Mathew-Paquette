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
    lcd1602_clear(); /* Clear old text and characters from both LCD rows. */

    lcd1602_set_cursor(0, 0); /* Move to the first column of the top row. */
    lcd1602_print("Enter PIN:"); /* Display the PIN-entry title. */

    lcd1602_set_cursor(0, 1); /* Move to the first column of the bottom row. */
    lcd1602_print("    "); /* Clear the bottom row with four blank spaces. */

    lcd1602_set_cursor(0, 1); /* Put the cursor back before the four PIN positions. */
    rgb_blue(); /* Set the RGB LED to blue while waiting for PIN entry. */
}

/*
 * show_password
 *
 * password: PIN digits stored in the character array.
 * length: number of digits that have actually been entered.
 *
 * A 4-character mask is created and written to the entire bottom row.
 * Only the first "length" positions become stars, while remaining positions
 * remain blank. Using the length prevents stale array values from becoming stars.
 */
static void show_password(char password[], int length)
{
    char mask[5] = "    "; /* Start with four blank positions and a null terminator. */

    /* Replace a blank with a star for every entered PIN digit. */
    for (int i = 0; i < length; i++) {
        if (i < 4) { /* Never write beyond the four available LCD positions. */
            mask[i] = '*';
        }
    }

    lcd1602_set_cursor(0, 1); /* Move to the first position of the bottom row. */
    lcd1602_print(mask); /* Replace the complete bottom row with the star mask. */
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
                show_password(password, length);
            }
        }

        if (key == '*') {
            if (length > 0) {
                length--;
                password[length] = '\0';
                show_password(password, length);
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
 *
 * This is the ESP-IDF application's entry point. The FreeRTOS runtime calls
 * this function once after the system and startup services have initialized.
 * app_main configures the project's hardware, wakes the motion sensor,
 * provides a short startup indication, and then enters the PIN-entry loop.
 */
void app_main(void)
{
    /*
     * Initialize the general I/O hardware abstraction layer. This configures
     * the keypad GPIO lines and RGB LED pins before any keypad or LED access
     * is made later in the program.
     */
    io_hal_init();

    /*
     * Configure ESP32-S3 I2C port 0 as an I2C master and install the ESP-IDF
     * I2C driver. This prepares the shared I2C bus for both the LCD and
     * MPU-6050 devices.
     */
    i2c_devices_init();

    /*
     * Run the HD44780 4-bit startup sequence for the LCD1602 I2C backpack,
     * configure a 2-line display, enable the display, and clear old data.
     */
    lcd1602_init();

    /* Clear anything left over from the LCD power-on state. */
    lcd1602_clear();

    /* Move the cursor to column 0 of the top row. */
    lcd1602_set_cursor(0, 0);

    /* Display the startup status while hardware initialization completes. */
    lcd1602_print("System Starting");

    /* Set the RGB LED to blue to indicate that startup is in progress. */
    rgb_blue();

    /*
     * Write the MPU-6050 PWR_MGMT_1 register with 0x00. This releases the
     * sensor from sleep mode and enables normal accelerometer, gyroscope,
     * and temperature readings.
     */
    esp_err_t result = mpu6050_wake();

    /*
     * Check the I2C write result. ESP_OK means the wake command succeeded;
     * any other value indicates an I2C or MPU-6050 communication failure.
     * The failure is reported without stopping the PIN-entry application.
     */
    if (result != ESP_OK) {
        printf("MPU-6050 wake failed\n");
    }

    /*
     * Keep the startup message visible briefly and allow the sensor, LCD,
     * and other initialized peripherals to settle before proceeding.
     */
    vTaskDelay(pdMS_TO_TICKS(800));

    /*
     * Enter the application's continuous PIN-entry loop. This function does
     * not normally return because it repeatedly scans the keypad, updates
     * the LCD, checks the PIN, and controls the RGB LED indefinitely.
     */
    password_loop();
}
