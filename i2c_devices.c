/**
 * @file i2c_devices.c
 * @brief I2C drivers for the MPU-6050 sensor and LCD1602 display.
 *
 * This module configures ESP32-S3 I2C on GPIO 37 (SCL) and GPIO 38
 * (SDA). It provides functions to wake and read the MPU-6050 and initialize
 * and control an I2C-connected LCD1602 display.
 */

/*
 * i2c_devices.c - I2C hardware driver implementation
 *
 * This file controls two devices on I2C port 0:
 * 1. MPU-6050 sensor - reads acceleration, temperature, and gyroscope data.
 * 2. LCD1602 - displays text through an I2C backpack.
 *
 * Both devices share the ESP32-S3 I2C pins:
 * GPIO 38 = SDA (serial data)
 * GPIO 37 = SCL (serial clock)
 */

#include "i2c_devices.h"          /* Provides I2C pins, device addresses, and public function declarations. */
#include "driver/i2c.h"           /* Provides the ESP-IDF I2C master configuration and transfer functions. */
#include "freertos/task.h"        /* Provides vTaskDelay for timed pauses. */

#define I2C_PORT I2C_NUM_0        /* Select I2C controller number 0 for this project. */
#define WAIT_TIME 100              /* Maximum time, in milliseconds, for an I2C operation to finish. */

/*
 * LCD backpack control-bit definitions
 *
 * A PCF8574-style I2C backpack combines several LCD control signals into
 * one transmitted byte. The PCF8574 output pins then connect to the LCD:
 *
 * 0x08 = LCD_BACKLIGHT:   keeps the LCD backlight circuit enabled.
 * 0x04 = LCD_ENABLE:      generates the pulse that latches LCD data.
 * 0x01 = LCD_DATA:        tells the LCD that this byte is a character.
 * 0x00 = LCD_COMMAND:     tells the LCD that this byte is an instruction.
 */
#define LCD_BACKLIGHT 0x08
#define LCD_ENABLE    0x04
#define LCD_COMMAND   0x00
#define LCD_DATA      0x01

/*
 * i2c_devices_init()
 *
 * Configures I2C port 0 and prepares it to communicate as an I2C master.
 * A master initiates and controls transfers, while the MPU-6050 and LCD
 * backpack act as I2C slave devices.
 */
void i2c_devices_init(void)
{
    /* Create an I2C configuration structure and initialize all fields to 0. */
    i2c_config_t config = {0};

    /* Select master mode because this ESP32-S3 will start every transfer. */
    config.mode = I2C_MODE_MASTER;

    /* Configure GPIO 38 as the SDA serial-data line. */
    config.sda_io_num = I2C_SDA_GPIO;

    /* Configure GPIO 37 as the SCL serial-clock line. */
    config.scl_io_num = I2C_SCL_GPIO;

    /* Enable the ESP32-S3 internal pull-up resistor for the SDA line. */
    config.sda_pullup_en = GPIO_PULLUP_ENABLE;

    /* Enable the ESP32-S3 internal pull-up resistor for the SCL line. */
    config.scl_pullup_en = GPIO_PULLUP_ENABLE;

    /* Set the I2C clock frequency to 100 kHz. */
    config.master.clk_speed = I2C_SPEED;

    /* Apply the SDA, SCL, pull-up, master, and clock settings to I2C port 0. */
    i2c_param_config(I2C_PORT, &config);

    /*
     * Install the ESP-IDF I2C peripheral driver.
     * The remaining arguments disable receive/send buffers and interrupt allocation
     * because this project uses the simple blocking master-write functions.
     */
    i2c_driver_install(I2C_PORT, I2C_MODE_MASTER, 0, 0, 0);
}

/*
 * mpu6050_wake()
 *
 * The MPU-6050 starts in sleep mode by default. This function writes 0x00
 * into PWR_MGMT_1 (register 0x6B), which disables sleep mode and allows
 * sensor measurements to be read.
 */
esp_err_t mpu6050_wake(void)
{
    /* First byte = register 0x6B; second byte = 0x00 (wake/default clock source). */
    uint8_t message[2] = {0x6B, 0x00};

    /*
     * Write both bytes to MPU-6050 address 0x68 on I2C port 0.
     * Return ESP_OK if the transfer succeeds, or an ESP-IDF error code if it fails.
     * WAIT_TIME is converted from milliseconds into RTOS ticks for the timeout.
     */
    return i2c_master_write_to_device(I2C_PORT, MPU6050_ADDRESS,
                                      message, 2,
                                      pdMS_TO_TICKS(WAIT_TIME));
}

/*
 * mpu6050_read()
 *
 * Reads one 14-byte MPU-6050 measurement block. It starts at register 0x3B,
 * which contains the upper byte of acceleration on the X axis. The remaining
 * bytes continue through acceleration, temperature, and gyroscope readings.
 */
esp_err_t mpu6050_read(uint8_t data[14])
{
    /* Select the first register: ACCEL_XOUT_H at address 0x3B. */
    uint8_t first_register = 0x3B;

    /*
     * Send the starting register address to the MPU-6050, then read 14 bytes.
     * The 14 bytes are copied into the caller's data array in register order.
     * Return ESP_OK for success or an ESP-IDF error code for a failed transfer.
     */
    return i2c_master_write_read_device(I2C_PORT, MPU6050_ADDRESS,
                                        &first_register, 1,
                                        data, 14,
                                        pdMS_TO_TICKS(WAIT_TIME));
}

/*
 * lcd_send_byte()
 *
 * Sends one 8-bit control byte to the LCD1602 I2C backpack.
 * This function is private because only the LCD helper functions need to use it.
 */
static void lcd_send_byte(uint8_t byte)
{
    /*
     * Send the 1-byte value to the LCD backpack at address 0x27.
     * The current I2C controller and a 100 ms timeout are used.
     * The function is void, so this project does not inspect its I2C return value.
     */
    i2c_master_write_to_device(I2C_PORT, LCD_ADDRESS,
                                &byte, 1,
                                pdMS_TO_TICKS(WAIT_TIME));
}

/*
 * lcd_send_four_bits()
 *
 * Sends exactly one 4-bit nibble to the LCD1602's D7-D4 data lines.
 * It also sets command/data mode and creates an enable pulse so the LCD
 * controller copies the nibble into its internal register.
 *
 * four_bits: value whose lower 4 bits form the nibble to send.
 * mode: LCD_COMMAND (0x00) or LCD_DATA (0x01).
 */
static void lcd_send_four_bits(uint8_t four_bits, uint8_t mode)
{
    /*
     * Mask four_bits with 0x0F to keep only bits 3-0.
     * Shift the nibble left by 4 places so it becomes LCD pins D7-D4.
     * For example, nibble 0x03 becomes control byte data 0x30.
     */
    uint8_t byte = (four_bits & 0x0F) << 4;

    /*
     * Combine the D7-D4 nibble with mode and backlight bits using OR (|).
     * mode is 0 for commands or 1 for characters.
     * LCD_BACKLIGHT is 1 in bit 3, which keeps the backpack backlight on.
     */
    byte = byte | mode | LCD_BACKLIGHT;

    /*
     * Add LCD_ENABLE to the byte and send it over I2C.
     * Setting bit 2 to 1 creates the high phase of the enable pulse.
     * The LCD controller detects this pulse and copies the D7-D4 lines.
     */
    lcd_send_byte(byte | LCD_ENABLE);

    /* Keep the enable line high for 1 microsecond. */
    esp_rom_delay_us(1);

    /* Send the same byte with the enable bit cleared, ending the pulse. */
    lcd_send_byte(byte);

    /* Wait 50 microseconds before sending the next nibble or operation. */
    esp_rom_delay_us(50);
}

/*
 * lcd_send()
 *
 * Sends one complete 8-bit LCD byte. Because the LCD is in 4-bit mode,
 * it sends the upper nibble first and the lower nibble second.
 * For example, 0x28 is sent as nibble 0x2 and then nibble 0x8.
 *
 * byte: 8-bit LCD command or character code.
 * mode: LCD_COMMAND or LCD_DATA.
 */
static void lcd_send(uint8_t byte, uint8_t mode)
{
    /*
     * Shift byte right by 4 bits to move bits 7-4 into the lower nibble.
     * lcd_send_four_bits masks the result and sends it as D7-D4.
     */
    lcd_send_four_bits(byte >> 4, mode);

    /*
     * Pass the original byte to lcd_send_four_bits. It masks with 0x0F,
     * so only bits 3-0 are sent as the lower nibble.
     */
    lcd_send_four_bits(byte, mode);
}

/*
 * lcd1602_init()
 *
 * Initializes the LCD1602 from its power-on state. The multiple 0x03
 * transmissions and 0x02 transmission place the HD44780 controller into
 * 4-bit mode before normal function, display, and entry-mode commands are sent.
 */
void lcd1602_init(void)
{
    /* Wait 50 ms after power-up for the LCD controller to stabilize. */
    vTaskDelay(pdMS_TO_TICKS(50));

    /*
     * Send the first 0x03 function-set nibble. This is the first attempt in
     * the HD44780 startup sequence to leave an unknown 8-bit power-on state.
     */
    lcd_send_four_bits(0x03, LCD_COMMAND);

    /* Wait 5 ms before repeating the reset nibble. */
    vTaskDelay(pdMS_TO_TICKS(5));

    /* Repeat 0x03 to help the LCD recognize the initialization sequence. */
    lcd_send_four_bits(0x03, LCD_COMMAND);

    /* Wait 150 microseconds before the third 0x03 transmission. */
    esp_rom_delay_us(150);

    /* Send 0x03 for the third time as required by the initialization sequence. */
    lcd_send_four_bits(0x03, LCD_COMMAND);

    /* Send 0x02 to select the LCD's 4-bit interface mode. */
    lcd_send_four_bits(0x02, LCD_COMMAND);

    /*
     * Send 0x28 using lcd_send(), which transmits nibbles 0x2 then 0x8.
     * This sets: 4-bit interface, 2 lines, and 5x8-dot characters.
     */
    lcd_send(0x28, LCD_COMMAND);

    /*
     * Send 0x0C to turn the display on while keeping the cursor hidden
     * and disabling cursor blinking.
     */
    lcd_send(0x0C, LCD_COMMAND);

    /*
     * Send 0x06 so text advances the cursor to the right after each character
     * instead of shifting the entire display left or right.
     */
    lcd_send(0x06, LCD_COMMAND);

    /* Clear all characters and reset the cursor after initialization. */
    lcd1602_clear();
}

/*
 * lcd1602_clear()
 *
 * Sends the LCD Clear Display command. The LCD needs additional time after
 * this command because clearing its full character memory is slower than
 * sending one regular character.
 */
void lcd1602_clear(void)
{
    /* Send 0x01 as a command to erase display memory and reset the cursor. */
    lcd_send(0x01, LCD_COMMAND);

    /* Wait 2 ms for the LCD controller to finish clearing the display. */
    vTaskDelay(pdMS_TO_TICKS(2));
}

/*
 * lcd1602_set_cursor()
 *
 * Moves the cursor to a specific row and column by sending a DDRAM address
 * to the LCD. DDRAM stores which character is displayed at each position.
 *
 * column: zero-based column number, normally 0 through 15 on LCD1602.
 * row: 0 for the top line or 1 for the bottom line.
 */
void lcd1602_set_cursor(uint8_t column, uint8_t row)
{
    /* Declare a variable that will hold the base memory address for the row. */
    uint8_t address;

    /* If row is 0, the top line should begin at DDRAM address 0x00. */
    if (row == 0) {
        address = 0x00;
    }

    /* For every other row value, use 0x40 because the bottom line starts there. */
    else {
        address = 0x40;
    }

    /*
     * 0x80 is the Set DDRAM Address command bit pattern.
     * ORing address and column adds the selected column offset.
     * For example, row 1 + column 3 becomes 0x80 | 0x40 | 0x03 = 0xC3.
     */
    lcd_send(0x80 | address | column, LCD_COMMAND);
}

/*
 * lcd1602_print()
 *
 * Displays a null-terminated C string. Every character is sent separately
 * as LCD data, and each character advances the LCD cursor automatically.
 *
 * text: pointer to the first character in a string ending with '\0'.
 */
void lcd1602_print(const char *text)
{
    /* Start with an array/string index of zero, the first character. */
    int i = 0;

    /* Repeat until text[i] is the null-character terminator '\0'. */
    while (text[i] != '\0') {
        /* Send this character's ASCII value to the LCD as character data. */
        lcd_send(text[i], LCD_DATA);

        /* Increment the index to move to the next character in the string. */
        i++;
    }
}
