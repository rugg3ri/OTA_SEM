/**
 * @file lcd1602.h
 * @brief Driver simplificado para pantalla LCD 16x2 por I2C
 */

#ifndef LCD1602_H
/* Define to prevent recursive inclusion -------------------------------------*/
#define LCD1602_H

/* Functions -----------------------------------------------------------------*/
/**
 * @brief Inicializa el puerto I2C y configura la pantalla LCD.
 */
void lcd1602_init(void);

/**
 * @brief Borra todo el contenido de la pantalla.
 */
void lcd1602_clear(void);

/**
 * @brief Escribe dos líneas de texto en la pantalla simultáneamente.
 */
void lcd1602_write_lines(const char* line1, const char* line2);

#endif