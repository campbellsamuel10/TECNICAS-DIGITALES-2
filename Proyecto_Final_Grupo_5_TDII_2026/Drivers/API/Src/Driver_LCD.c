/*
 * Driver_LCD.c
 *
 * Implementación del driver para display LCD 16x2 (controlador HD44780)
 * conectado mediante un adaptador I2C basado en el expansor PCF8574.
 *
 * El expansor tiene 8 salidas: los 4 bits altos se conectan a D4-D7 del
 * display y los 4 bits bajos a las líneas de control (RS, RW, EN y
 * retroiluminación). Por eso cada byte se envía en dos mitades (nibbles)
 * y cada mitad se "confirma" con un pulso en la línea EN.
 *
 *  Created on: 25 NOV 2026
 *      Author: GRUPO 5_2026
 *      GUZMÁN CARDOSO MELANI
 *      SANCHEZ LUCIANA NATALÍ
 *      CAMPBELL SAMUEL
 *      PALACIOS FRANCO
 */

#include "Driver_LCD.h"
#include <stddef.h>

/*
 * Máscaras de las líneas de control en los 4 bits bajos del PCF8574.
 *  - RS: selección de registro (0 = comando, 1 = dato/carácter).
 *  - RW: lectura/escritura. Se deja siempre en 0 porque solo se escribe.
 *  - EN: habilitación; el display toma el dato en el flanco descendente.
 *  - BACKLIGHT: mantiene encendida la retroiluminación.
 */
#define LCD_PIN_RS          0x01
#define LCD_PIN_RW          0x02
#define LCD_PIN_EN          0x04
#define LCD_PIN_BACKLIGHT   0x08

/*
 * Comandos "Set DDRAM address" para el comienzo de cada fila de un
 * display 16x2: la fila 0 empieza en la dirección 0x00 y la fila 1 en
 * 0x40. El bit 7 en 1 indica que se trata de este comando.
 */
#define LCD_ROW0_ADDR       0x80
#define LCD_ROW1_ADDR       0xC0
#define LCD_MAX_COLS        16

/*
 * LCD_EnviarByte (función privada)
 *
 * Divide el byte en nibble alto y nibble bajo, y arma una trama de 4
 * bytes para el PCF8574:
 *
 *   trama[0]: nibble alto con EN = 1
 *   trama[1]: nibble alto con EN = 0   -> flanco descendente, el display lo toma
 *   trama[2]: nibble bajo con EN = 1
 *   trama[3]: nibble bajo con EN = 0   -> flanco descendente, el display lo toma
 *
 * Las cuatro escrituras se envían en una sola transacción I2C. En todas
 * se mantienen los flags recibidos (RS) y la retroiluminación encendida.
 */
static void LCD_EnviarByte(LCD_t *lcd, uint8_t data, uint8_t flags)
{
  uint8_t nibbleAlto;
  uint8_t nibbleBajo;
  uint8_t trama[4];

  if (lcd == NULL || lcd->write == NULL)
  {
    return;
  }

  nibbleAlto = (uint8_t)(data & 0xF0);
  nibbleBajo = (uint8_t)((data << 4) & 0xF0);

  trama[0] = (uint8_t)(nibbleAlto | flags | LCD_PIN_BACKLIGHT | LCD_PIN_EN);
  trama[1] = (uint8_t)(nibbleAlto | flags | LCD_PIN_BACKLIGHT);
  trama[2] = (uint8_t)(nibbleBajo | flags | LCD_PIN_BACKLIGHT | LCD_PIN_EN);
  trama[3] = (uint8_t)(nibbleBajo | flags | LCD_PIN_BACKLIGHT);

  lcd->write(lcd->address, trama, 4);
}

/*
 * LCD_EnviarComando (función privada)
 *
 * Envía un byte con RS = 0, por lo que el display lo interpreta como
 * instrucción (borrar, mover cursor, configurar, etc.).
 */
static void LCD_EnviarComando(LCD_t *lcd, uint8_t cmd)
{
  LCD_EnviarByte(lcd, cmd, 0x00);
}

/*
 * LCD_EnviarCaracter (función privada)
 *
 * Envía un byte con RS = 1, por lo que el display lo interpreta como un
 * carácter ASCII y lo muestra en la posición actual del cursor.
 */
static void LCD_EnviarCaracter(LCD_t *lcd, uint8_t caracter)
{
  LCD_EnviarByte(lcd, caracter, LCD_PIN_RS);
}

/*
 * LCD_Inicializar
 *
 * Guarda la dirección y los callbacks en la instancia. Si alguno de los
 * callbacks no es válido, sale sin tocar el bus.
 *
 * Después ejecuta la secuencia de arranque recomendada por la hoja de
 * datos del HD44780: tras el encendido el controlador está en modo de
 * 8 bits, así que primero se envía tres veces la instrucción 0x30 para
 * sincronizarlo, y luego 0x20 para pasarlo a modo de 4 bits. Los
 * retardos entre pasos respetan los tiempos mínimos del controlador.
 *
 * Finalmente se configura el funcionamiento normal:
 *   0x28: interfaz de 4 bits, 2 filas, caracteres de 5x8 puntos.
 *   0x08: display apagado mientras se configura.
 *   0x01: borrado de pantalla y cursor a (0, 0).
 *   0x06: el cursor avanza a la derecha, sin desplazar el texto.
 *   0x0C: display encendido, cursor oculto y sin parpadeo.
 */
void LCD_Inicializar(LCD_t *lcd, uint8_t addr, lcd_write_fn writeFn, lcd_delay_fn delayFn)
{
  if (lcd == NULL)
  {
    return;
  }

  lcd->address = addr;
  lcd->write   = writeFn;
  lcd->delay   = delayFn;

  if (lcd->delay == NULL || lcd->write == NULL)
  {
    return;
  }

  /* Sincronización y paso a modo de 4 bits */
  lcd->delay(50);
  LCD_EnviarComando(lcd, 0x30);
  lcd->delay(5);
  LCD_EnviarComando(lcd, 0x30);
  lcd->delay(1);
  LCD_EnviarComando(lcd, 0x30);
  lcd->delay(10);
  LCD_EnviarComando(lcd, 0x20);
  lcd->delay(10);

  /* Configuración de funcionamiento normal */
  LCD_EnviarComando(lcd, 0x28);
  lcd->delay(1);
  LCD_EnviarComando(lcd, 0x08);
  lcd->delay(1);
  LCD_EnviarComando(lcd, 0x01);
  lcd->delay(2);
  LCD_EnviarComando(lcd, 0x06);
  lcd->delay(1);
  LCD_EnviarComando(lcd, 0x0C);
}

/*
 * LCD_EnviarCadena
 *
 * Recorre la cadena carácter por carácter hasta encontrar '\0' y envía
 * cada uno como dato. El display avanza el cursor solo, gracias a la
 * configuración 0x06 hecha en la inicialización.
 */
void LCD_EnviarCadena(LCD_t *lcd, char *str)
{
  if (lcd == NULL || str == NULL)
  {
    return;
  }

  while (*str != '\0')
  {
    LCD_EnviarCaracter(lcd, (uint8_t)(*str));
    str++;
  }
}

/*
 * LCD_Apuntar
 *
 * Calcula la dirección de la memoria DDRAM que corresponde a la fila y
 * columna pedidas: dirección base de la fila + número de columna. La
 * columna se limita a 15 para no escribir fuera de la parte visible, y
 * cualquier fila distinta de 0 se trata como la fila 1.
 */
void LCD_Apuntar(LCD_t *lcd, uint8_t row, uint8_t col)
{
  uint8_t direccionDdram;

  if (lcd == NULL)
  {
    return;
  }

  if (col >= LCD_MAX_COLS)
  {
    col = LCD_MAX_COLS - 1;
  }

  direccionDdram = (row == 0) ? LCD_ROW0_ADDR : LCD_ROW1_ADDR;
  direccionDdram = (uint8_t)(direccionDdram + col);
  LCD_EnviarComando(lcd, direccionDdram);
}

/*
 * LCD_Limpiar
 *
 * Envía la instrucción 0x01 (borrar pantalla y volver a (0, 0)) y espera
 * 2 ms, porque esta instrucción es de las más lentas del controlador
 * (aprox. 1,52 ms) y cualquier comando enviado antes se perdería.
 */
void LCD_Limpiar(LCD_t *lcd)
{
  if (lcd == NULL)
  {
    return;
  }

  LCD_EnviarComando(lcd, 0x01U);
  if (lcd->delay != NULL)
  {
    lcd->delay(2);
  }
}
