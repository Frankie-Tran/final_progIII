#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include <string.h>
#include "i2c_lcd_pcf8574.h"
#include "esp_system.h"
#include "final_progIII.h"

static const char *TAG = "MPU6050";
i2c_lcd_pcf8574_handle_t lcd;

// keypad setting
int rows[4] = {36, 35, 0, 45};
int cols[4] = {48, 47, 21, 20};
char keys[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}};

esp_err_t i2c_master_init()
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };

    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK)
        return err;

    return i2c_driver_install(I2C_MASTER_NUM,
                              conf.mode,
                              I2C_MASTER_RX_BUF_DISABLE,
                              I2C_MASTER_TX_BUF_DISABLE,
                              0);
}

void lcd_printing(int ROWS, int COLS, const char* print)
{
    lcd_set_cursor(&lcd, ROWS, COLS);
    lcd_print(&lcd, print);
}

void lcd_clearup()
{
    lcd_clear(&lcd);
}
/*
Name -        i2c_send_data_block
Description - sends a block of data over the I²C bus to a peripheral device using the i2c_master_write_to_device() API
Parameters -  uint8_t device_addr: the 7-bit I²C address of the peripheral
              uint8_t *data: a pointer to the data block/buffer to be sent
              size_t length: the number of bytes to send
Returns -     esp_err_t status returned by i2c_master_write_to_device() to indicate success or failure
*/

esp_err_t i2c_send_data_block(uint8_t device_addr, uint8_t *data, size_t length)
{
    return i2c_master_write_to_device(I2C_MASTER_NUM,
                                      device_addr,
                                      data,
                                      length,
                                      pdMS_TO_TICKS(1000));
}

void lcd_setup()
{
    lcd_init(&lcd, LCD_ADDR, I2C_MASTER_NUM);
    lcd_begin(&lcd, LCD_COLS, LCD_ROWS);
    lcd_set_backlight(&lcd, 255); // Turn on the backlight
}

/*
Name -        i2c_read_byte
Description - sends a block of data over the I²C bus to a peripheral device using the i2c_master_write_to_device() API
Parameters  -   uint8_t device_addr: the 7-bit I²C address of the peripheral
                uint8_t *data: a pointer to the data block/buffer to be sent
                size_t length: the number of bytes to send

Returns -     esp_err_t status returned by i2c_master_write_read_device() to indicate success or failure
*/

esp_err_t i2c_read_bytes(uint8_t device_addr, uint8_t start_reg, uint8_t *buffer, size_t length)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM,
                                        device_addr,
                                        &start_reg,
                                        1,
                                        buffer,
                                        length,
                                        1000 / portTICK_PERIOD_MS);
}

/*
 * Function: readKeyPadblock
 * -------------------
 * Reads the keypad and returns the pressed key in a blocking manner.
 */
char readKeyPadblock(char _keys[4][4], int _scancols[4], int _rowPins[4])
{
    char retVal = '\0'; // Variable to store the pressed key
    do
    {
        for (int i = 0; i < 4; i++)
        {
            // Set all rows high, then set the current row low
            for (int r = 0; r < 4; r++)
                gpio_set_level(_rowPins[r], 1);
            gpio_set_level(_rowPins[i], 0);
            vTaskDelay(pdMS_TO_TICKS(5)); // Small delay for stabilization

            // Check each column for a pressed key
            for (int j = 0; j < 4; j++)
            {
                if (gpio_get_level(_scancols[j]) == 0)
                {
                    retVal = _keys[i][j];          // Store the pressed key
                    vTaskDelay(pdMS_TO_TICKS(50)); // Debounce delay
                    while (gpio_get_level(_scancols[j]) == 0)
                        vTaskDelay(pdMS_TO_TICKS(50)); // Wait for key release
                    for (int r = 0; r < 4; r++)
                        gpio_set_level(_rowPins[r], 1); // Reset rows
                    return retVal;                      // Return the pressed key
                }
            }
        }
    } while (retVal == '\0'); // Repeat until a key is pressed

    return retVal;
}

/*
Name        -   i2c_acc_gyro_temp()
Description -   using the i2c sensor it can detect the gyroscope, accelaration and the temperature
Parameters  -   none
Returns     -   none
*/

void i2c_acc_gyro_temp()
{
    ESP_LOGI(TAG, "I2C initialized");

    uint8_t data2[2] = {MPU6050_PWR_MGMT_1, 0x00}; // Example data bytes to send
    // Wake up MPU6050 (clear sleep bit)
    ESP_ERROR_CHECK(i2c_send_data_block(MPU6050_ADDR, data2, sizeof(data2)));

    for (int w = 1; w < 3; w++)
    {
        uint8_t data[14];
        esp_err_t ret = i2c_read_bytes(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H, data, sizeof(data));

        int16_t ax = (data[0] << 8) | data[1];
        int16_t ay = (data[2] << 8) | data[3];
        int16_t az = (data[4] << 8) | data[5];
        int16_t ta = (data[6] << 8) | data[7];
        int16_t gx = (data[8] << 8) | data[9];
        int16_t gy = (data[10] << 8) | data[11];
        int16_t gz = (data[12] << 8) | data[13];

        float temp = (ta / 340 + 36.53);

        if (ret == ESP_OK)
        {
            ESP_LOGI(TAG, "Data read successfully");
        }
        else
        {
            ESP_LOGE(TAG, "Failed to read data: %s", esp_err_to_name(ret));
        }

        char buffer[64];
        lcd_clear(&lcd);
        lcd_set_cursor(&lcd, 0, 0);
        lcd_print(&lcd, "Accel:");
        lcd_set_cursor(&lcd, 7, 0);
        snprintf(buffer, sizeof(buffer), "X=%d      ", ax);
        lcd_print(&lcd, buffer);
        lcd_set_cursor(&lcd, 0, 1);
        snprintf(buffer, sizeof(buffer), "Y=%d Z=%d", ay, az);
        lcd_print(&lcd, buffer);
        vTaskDelay(pdMS_TO_TICKS(3000));

        lcd_clear(&lcd);
        lcd_set_cursor(&lcd, 0, 0);
        lcd_print(&lcd, "Gyro:");
        lcd_set_cursor(&lcd, 7, 0);
        snprintf(buffer, sizeof(buffer), "X=%d      ", gx);
        lcd_print(&lcd, buffer);
        lcd_set_cursor(&lcd, 0, 1);
        snprintf(buffer, sizeof(buffer), "Y=%d Z=%d", gy, gz);
        lcd_print(&lcd, buffer);
        vTaskDelay(pdMS_TO_TICKS(3000));

        lcd_clear(&lcd);
        lcd_set_cursor(&lcd, 0, 0);
        lcd_print(&lcd, "Temp:");
        lcd_set_cursor(&lcd, 6, 0);
        snprintf(buffer, sizeof(buffer), "%.2f            ", temp);
        lcd_print(&lcd, buffer);
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
    vTaskDelay(pdMS_TO_TICKS(500));
}

void setup_gpio()
{
    for (int i = 0; i < 4; i++)
    {
        gpio_set_direction(rows[i], GPIO_MODE_OUTPUT);
        gpio_set_level(rows[i], 1);
    }
    for (int i = 0; i < 4; i++)
    {
        gpio_set_direction(cols[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(cols[i], GPIO_PULLUP_ONLY); // all buttons are set as pullup configuration using the internal pullup resistor in the microcontroller
    }
    // setting leds as output
    gpio_set_direction(LED_Green, GPIO_MODE_OUTPUT);
    gpio_set_direction(LED_Red, GPIO_MODE_OUTPUT);
}

char scan_keypad()
{
    uint8_t scanVal;
    for (int i = 0; i < 4; i++)
    {
        scanVal = ~(1 << i);

        for (int j = 0; j < 4; j++)
        {
            // pins = rows
            // changed bitwise reads scanVal to (scanVal << j) & 1
            gpio_set_level(rows[j], (scanVal >> j) & 1); // here, 'pins' can be either row pins or column pins. Select the correct one
        }
        vTaskDelay(pdMS_TO_TICKS(5));

        for (int k = 0; k < 4; k++)
        {
            // colPins == 0
            if (gpio_get_level(cols[k]) == 0)
            { // pullup configuration
                while (gpio_get_level(cols[k]) == 0)
                {
                    vTaskDelay(pdMS_TO_TICKS(50));
                }
                return keys[i][k]; // placed i for rows and k for collums
            }
        }
    }
    return '\0';
}