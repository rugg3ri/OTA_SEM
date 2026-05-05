/**
    Copyright (C) 2025 The Sistemas Empotrados subject at UPV
    
    @file    lcd1602.c
          
    Modulo C que contiene las definiciones de las funciones que permiten usar la pantalla LCD.
*/

/* Includes ------------------------------------------------------------------*/
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "rom/ets_sys.h" 
#include "lcd1602.h"
/* Typedef -------------------------------------------------------------------*/
/* Define --------------------------------------------------------------------*/
#define I2C_MASTER_SDA_IO   GPIO_NUM_8 
#define I2C_MASTER_SCL_IO   GPIO_NUM_9 
#define I2C_MASTER_NUM      I2C_NUM_0
#define I2C_FREQ_HZ         100000
#define LCD_ADDR            0x27
/* Private macro -------------------------------------------------------------*/
/* Variables -----------------------------------------------------------------*/
/* Private function ---------- -----------------------------------------------*/
static void lcd_send_cmd_raw(uint8_t val) 
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (LCD_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, val, true);
    i2c_master_stop(cmd);
    i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);
}

static void lcd_send_nibble(uint8_t val, uint8_t rs) 
{
    uint8_t data = (val & 0xF0) | rs | 0x08; 
    lcd_send_cmd_raw(data | 0x04); 
    ets_delay_us(2);
    lcd_send_cmd_raw(data & ~0x04); 
    ets_delay_us(50);
}

static void lcd_send(uint8_t val, uint8_t rs) 
{
    lcd_send_nibble(val, rs);
    lcd_send_nibble(val << 4, rs);
}
/* Functions -----------------------------------------------------------------*/
void lcd1602_init(void)
{
    i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_FREQ_HZ,
    };
    i2c_param_config(I2C_MASTER_NUM, &i2c_conf);
    i2c_driver_install(I2C_MASTER_NUM, i2c_conf.mode, 0, 0, 0);

    vTaskDelay(pdMS_TO_TICKS(50)); 
    
    lcd_send_nibble(0x30, 0); 
    ets_delay_us(4500);  
    
    lcd_send_nibble(0x30, 0); 
    ets_delay_us(4500);  
    
    lcd_send_nibble(0x30, 0); 
    ets_delay_us(150);   
    
    
    lcd_send_nibble(0x20, 0); 
    ets_delay_us(150); 
    
    
    lcd_send(0x28, 0); 
    ets_delay_us(50);
    
    lcd_send(0x08, 0); 
    ets_delay_us(50);
    
    lcd_send(0x01, 0); 
    ets_delay_us(2000); 
    
    lcd_send(0x06, 0); 
    ets_delay_us(50);
    
    lcd_send(0x0C, 0); 
    ets_delay_us(50);
}

void lcd1602_clear(void) 
{
    lcd_send(0x01, 0);
    ets_delay_us(2000);
}

void lcd1602_write_lines(const char* line1, const char* line2) {
    char buffer[17];

    lcd_send(0x80, 0);
    snprintf(buffer, sizeof(buffer), "%-16s", line1); 
    for (int i = 0; i < 16 && buffer[i] != '\0'; i++) {
        lcd_send(buffer[i], 1);
    }

    lcd_send(0xC0, 0); 
    snprintf(buffer, sizeof(buffer), "%-16s", line2);
    for (int i = 0; i < 16 && buffer[i] != '\0'; i++) {
        lcd_send(buffer[i], 1);
    }
}
/* End of file ****************************************************************/


