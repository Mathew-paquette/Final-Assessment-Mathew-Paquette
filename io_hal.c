/**
 * @file io_hal.c
 * @brief GPIO keypad and RGB LED hardware abstraction layer.
 *
 * The 4x4 keypad uses rows 15-18 as outputs and columns 11-14 as pulled-up
 * inputs. The RGB LED uses GPIO 6 (red), GPIO 4 (green), and GPIO 5 (blue).
 */

#include "io_hal.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define DEBOUNCE_TIME 30

static gpio_num_t rows[4] = {15, 16, 17, 18};
static gpio_num_t columns[4] = {11, 12, 13, 14};

static char keys[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

static char last_key = '\0';

/*
 * io_hal_init
 * Configures the keypad rows as outputs, keypad columns as pulled-up inputs,
 * and the RGB LED pins as outputs. It then turns all rows high and turns off
 * the RGB LED.
 */
void io_hal_init(void)
{
    last_key = '\0';

    for (int i = 0; i < 4; i++) {
        gpio_reset_pin(rows[i]);
        gpio_set_direction(rows[i], GPIO_MODE_OUTPUT);

        gpio_reset_pin(columns[i]);
        gpio_set_direction(columns[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(columns[i], GPIO_PULLUP_ONLY);
    }

    gpio_reset_pin(RGB_RED_GPIO);
    gpio_reset_pin(RGB_GREEN_GPIO);
    gpio_reset_pin(RGB_BLUE_GPIO);
    gpio_set_direction(RGB_RED_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_direction(RGB_GREEN_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_direction(RGB_BLUE_GPIO, GPIO_MODE_OUTPUT);

    for (int i = 0; i < 4; i++) {
        gpio_set_level(rows[i], 1);
    }

    rgb_off();
}

/*
 * keypad_read
 * Activates one keypad row at a time and checks all four column inputs.
 * It returns the character at the first detected row-column connection.
 */
static char keypad_read(void)
{
    char found_key = '\0';

    for (int row = 0; row < 4; row++) {
        gpio_set_level(rows[row], 0);

        for (int column = 0; column < 4; column++) {
            if (gpio_get_level(columns[column]) == 0) {
                found_key = keys[row][column];
            }
        }

        gpio_set_level(rows[row], 1);
    }

    return found_key;
}

/*
 * keypad_scan
 * Debounces keypad input and returns a character only once for each new
 * key press. Holding a key or pressing a key briefly for less than 30 ms
 * does not produce repeated or unstable input.
 */
char keypad_scan(void)
{
    char found_key = keypad_read();

    // A key has been released.
    if (found_key == '\0') {
        last_key = '\0';
        return '\0';
    }

    // Ignore the key while it remains held.
    if (found_key == last_key) {
        return '\0';
    }

    // Wait briefly, then check that the same key is still pressed.
    vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_TIME));

    if (keypad_read() != found_key) {
        return '\0';
    }

    last_key = found_key;
    return found_key;
}

/*
 * rgb_red
 * Turns on the active-low red channel and turns off the green and blue channels.
 */
void rgb_red(void)
{
    gpio_set_level(RGB_RED_GPIO, 0);
    gpio_set_level(RGB_GREEN_GPIO, 1);
    gpio_set_level(RGB_BLUE_GPIO, 1);
}

/*
 * rgb_green
 * Turns on the active-low green channel and turns off the red and blue channels.
 */
void rgb_green(void)
{
    gpio_set_level(RGB_RED_GPIO, 1);
    gpio_set_level(RGB_GREEN_GPIO, 0);
    gpio_set_level(RGB_BLUE_GPIO, 1);
}

/*
 * rgb_blue
 * Turns on the active-low blue channel and turns off the red and green channels.
 */
void rgb_blue(void)
{
    gpio_set_level(RGB_RED_GPIO, 1);
    gpio_set_level(RGB_GREEN_GPIO, 1);
    gpio_set_level(RGB_BLUE_GPIO, 0);
}

/*
 * rgb_off
 * Sets all RGB LED channels to their inactive state, turning the LED off.
 */
void rgb_off(void)
{
    gpio_set_level(RGB_RED_GPIO, 0);
    gpio_set_level(RGB_GREEN_GPIO, 0);
    gpio_set_level(RGB_BLUE_GPIO, 0);
}
