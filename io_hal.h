/**
 * @file io_hal.h
 * @brief Public interface for keypad and RGB LED GPIO functions.
 */

#ifndef IO_HAL_H
#define IO_HAL_H

// Keypad GPIOs
#define KEYPAD_ROW0_GPIO 15
#define KEYPAD_ROW1_GPIO 16
#define KEYPAD_ROW2_GPIO 17
#define KEYPAD_ROW3_GPIO 18
#define KEYPAD_COL0_GPIO 11
#define KEYPAD_COL1_GPIO 12
#define KEYPAD_COL2_GPIO 13
#define KEYPAD_COL3_GPIO 14

// RGB LED GPIOs
#define RGB_RED_GPIO   6
#define RGB_GREEN_GPIO 4
#define RGB_BLUE_GPIO  5

void io_hal_init(void);
char keypad_scan(void);
void rgb_red(void);
void rgb_green(void);
void rgb_blue(void);
void rgb_off(void);

#endif // IO_HAL_H
