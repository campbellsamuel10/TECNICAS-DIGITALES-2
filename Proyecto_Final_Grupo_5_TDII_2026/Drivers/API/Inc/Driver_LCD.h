/**
 * @file    Driver_LCD.h
 * @brief   Driver portable para display LCD 16x2 (HD44780) con adaptador I2C (PCF8574).
 *
 * @details El display se maneja en modo de 4 bits a través del expansor I2C.
 *          El acceso al bus I2C y los retardos se delegan en funciones
 *          callback provistas por la capa de infraestructura, por lo que el
 *          driver no depende de la HAL de ST.
 *
 * @author  GRUPO 5_2026:
 *          GUZMÁN CARDOSO MELANI,
 *          SANCHEZ LUCIANA NATALÍ,
 *          CAMPBELL SAMUEL,
 *          PALACIOS FRANCO
 * @date    25 NOV 2026
 */

#ifndef DRIVER_LCD_H_
#define DRIVER_LCD_H_

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief  Tipo de función callback para retardos bloqueantes.
 * @param  ms  Duración del retardo, en milisegundos.
 * @retval None
 */
typedef void (*lcd_delay_fn)(uint32_t ms);

/**
 * @brief  Tipo de función callback para escribir bytes en el bus I2C.
 * @param  addr  Dirección I2C del esclavo, desplazada a la izquierda (convención HAL).
 * @param  data  Puntero al buffer de bytes a transmitir.
 * @param  len   Cantidad de bytes a transmitir.
 * @retval true  La transmisión fue exitosa.
 * @retval false Ocurrió un error en el bus I2C.
 */
typedef bool (*lcd_write_fn)(uint8_t addr, uint8_t *data, uint16_t len);

/**
 * @brief  Descriptor de instancia del display LCD 16x2.
 */
typedef struct {
    uint8_t      address;  /**< Dirección I2C del adaptador, desplazada a la izquierda (ej.: 0x27 << 1). */
    lcd_write_fn write;    /**< Callback de escritura I2C. */
    lcd_delay_fn delay;    /**< Callback de retardo en milisegundos. */
} LCD_t;

/**
 * @brief  Inicializa la instancia y ejecuta la secuencia de arranque del HD44780 en 4 bits.
 * @param  lcd      Puntero a la instancia LCD_t a inicializar.
 * @param  addr     Dirección I2C del adaptador, desplazada a la izquierda.
 * @param  writeFn  Callback de escritura I2C.
 * @param  delayFn  Callback de retardo en milisegundos.
 * @retval None
 * @note   Función bloqueante (aprox. 90 ms). Debe llamarse una sola vez,
 *         antes del lazo principal. Al terminar, el display queda encendido,
 *         limpio y sin cursor visible.
 */
void LCD_Inicializar(LCD_t *lcd, uint8_t addr, lcd_write_fn writeFn, lcd_delay_fn delayFn);

/**
 * @brief  Escribe una cadena de caracteres desde la posición actual del cursor.
 * @param  lcd  Puntero a la instancia LCD_t.
 * @param  str  Cadena terminada en '\0'.
 * @retval None
 * @note   No hay salto de línea automático: los caracteres que excedan la
 *         columna 15 no se ven en la fila actual.
 */
void LCD_EnviarCadena(LCD_t *lcd, char *str);

/**
 * @brief  Ubica el cursor en la fila y columna indicadas.
 * @param  lcd  Puntero a la instancia LCD_t.
 * @param  row  Fila: 0 (superior) o 1 (inferior). Cualquier valor distinto de 0 selecciona la fila 1.
 * @param  col  Columna: 0 a 15. Valores mayores se limitan a 15.
 * @retval None
 */
void LCD_Apuntar(LCD_t *lcd, uint8_t row, uint8_t col);

/**
 * @brief  Borra el display y lleva el cursor a la posición (0, 0).
 * @param  lcd  Puntero a la instancia LCD_t.
 * @retval None
 * @note   Incluye un retardo bloqueante de 2 ms, el tiempo que necesita el
 *         controlador para completar el borrado.
 */
void LCD_Limpiar(LCD_t *lcd);

#endif /* DRIVER_LCD_H_ */
