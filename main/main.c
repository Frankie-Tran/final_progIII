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

bool unlocked = false;

void app_main()
{
    ESP_ERROR_CHECK(i2c_master_init());
    setup_gpio();
    const char *correct_code = "1234"; // Correct access code

    lcd_setup();

    while (1)
    {
        gpio_set_level(LED_Green, 0); // Turn off green LED
        unlocked = false;             // Reset unlocked state
        char entered_code[5] = {0};   // Buffer for entered code
        int index = 0;                // Index for entered code
        printf("System running....\n");
        lcd_clearup();
        lcd_printing(0, 0, "Enter Code:");

            while (unlocked == false) // Loop until unlocked
        {
            char key = readKeyPadblock(keys, cols, rows); // Read keypad input
            if (key >= '0' && key <= '9')                 // Check if input is a digit
            {
                entered_code[index++] = key; // Store the digit
                lcd_printing(12, 0, "*");

                if (index == 4) // If 4 digits are entered
                {
                    entered_code[4] = '\0'; // Null-terminate the string

                    if (strcmp(entered_code, correct_code) == 0) // Check if code is correct
                    {
                        lcd_printing(0, 0, "Access Granted!");
                        gpio_set_level(LED_Green, 1);    // Turn on green LED
                        vTaskDelay(pdMS_TO_TICKS(5000)); // Wait 5 seconds
                        gpio_set_level(LED_Green, 0);    // Turn oFF green LED
                        i2c_acc_gyro_temp();
                    }
                    else // If code is incorrect
                    {
                        lcd_printing(0, 0, "Access Denied");
                        gpio_set_level(LED_Red, 1);      // Turn on red LED
                        vTaskDelay(pdMS_TO_TICKS(2000)); // Wait 2 seconds
                        gpio_set_level(LED_Red, 0);      // Turn off red LED
                        index = 0;                       // Reset index
                    }
                    unlocked = true; // Set unlocked state
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}