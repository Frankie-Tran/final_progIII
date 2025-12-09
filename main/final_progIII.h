#ifndef FINAL_progIII_H
#define FINAL_progIII_H

#define I2C_MASTER_SCL_IO 37 // SCL pin for ESP32-S3
#define I2C_MASTER_SDA_IO 38 // SDA pin for ESP32-S3
#define I2C_MASTER_NUM I2C_NUM_0
#define I2C_MASTER_FREQ_HZ 400000 // 400 kHz (Fast mode)
#define I2C_MASTER_TX_BUF_DISABLE 0
#define I2C_MASTER_RX_BUF_DISABLE 0

#define MPU6050_ADDR 0x68 // AD0 = GND
#define MPU6050_WHO_AM_I_REG 0x75
#define MPU6050_PWR_MGMT_1 0x6B
#define MPU6050_ACCEL_XOUT_H 0x3B // Register address to begin with

#define LCD_ADDR 0x27 // I2C address of the LCD
#define LCD_COLS 16   // Number of columns in the LCD
#define LCD_ROWS 2    // Number of rows in the LCD

// Global variable to track if the system is unlocked
extern bool unlocked;

// keypad setting
extern int rows[4];
extern int cols[4];
extern char keys[4][4];
// ---------------- Pin configuration -------------
#define LED_Red 1
#define LED_Green 2

// function declaration
void i2c_acc_gyro_temp();
char readKeyPadblock(char _keys[4][4], int _scancols[4], int _rowPins[4]);
void setup_gpio();
char scan_keypad();
esp_err_t i2c_send_data_block(uint8_t device_addr, uint8_t *data, size_t length);
esp_err_t i2c_read_bytes(uint8_t device_addr, uint8_t start_reg, uint8_t *buffer, size_t length);
esp_err_t i2c_master_init();
void lcd_setup();
void lcd_clearup();
void lcd_printing(int ROWS, int COLS, const char* print);

#endif