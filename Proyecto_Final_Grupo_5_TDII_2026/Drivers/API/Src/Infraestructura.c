/*
 * Infraestructura.c
 *
 * Implementación de la capa de infraestructura. Cada función adapta una
 * llamada de la HAL de ST a la firma que esperan los drivers portables.
 * Es el único archivo de la carpeta API que incluye main.h y accede a
 * los handles de los periféricos.
 *
 *  Created on: 25 NOV 2026
 *      Author: GRUPO 5_2026
 *      GUZMÁN CARDOSO MELANI
 *      SANCHEZ LUCIANA NATALÍ
 *      CAMPBELL SAMUEL
 *      PALACIOS FRANCO
 */

#include "Infraestructura.h"
#include "main.h"
#include <stddef.h>

/*
 * Handles de los periféricos. Están definidos en main.c (los genera
 * CubeMX) y aquí solo se declaran para poder usarlos.
 */
extern I2C_HandleTypeDef  hi2c1;
extern ADC_HandleTypeDef  hadc1;
extern UART_HandleTypeDef huart5;

/*
 * Tiempos máximos de espera de las operaciones HAL, en milisegundos.
 *  - I2C y transmisión UART: 100 ms, de sobra para los pocos bytes que
 *    se envían; si se supera, se asume que el dispositivo no responde.
 *  - Recepción UART: 1 ms, para que la consulta de comandos Bluetooth
 *    no frene la máquina de estados cuando no llega nada.
 *  - ADC: 50 ms, muy por encima del tiempo real de una conversión.
 */
#define INFRA_I2C_TIMEOUT_MS      100
#define INFRA_UART_TX_TIMEOUT_MS  100
#define INFRA_UART_RX_TIMEOUT_MS  1
#define INFRA_ADC_TIMEOUT_MS      50

/* ====================================================================== */
/* I2C1                                                                    */
/* ====================================================================== */

/*
 * Infra_I2C_Write
 *
 * Valida los parámetros y transmite el buffer como maestro I2C. Devuelve
 * true solo si la HAL informó HAL_OK (el esclavo respondió con ACK y la
 * transmisión terminó dentro del tiempo de espera).
 */
bool Infra_I2C_Write(uint8_t addr, uint8_t *data, uint16_t len)
{
  if (data == NULL || len == 0)
  {
    return false;
  }

  return (HAL_I2C_Master_Transmit(&hi2c1, addr, data, len, INFRA_I2C_TIMEOUT_MS) == HAL_OK);
}

/*
 * Infra_I2C_Read
 *
 * Valida los parámetros y recibe len bytes como maestro I2C. Devuelve
 * true solo si la HAL informó HAL_OK.
 */
bool Infra_I2C_Read(uint8_t addr, uint8_t *data, uint16_t len)
{
  if (data == NULL || len == 0)
  {
    return false;
  }

  return (HAL_I2C_Master_Receive(&hi2c1, addr, data, len, INFRA_I2C_TIMEOUT_MS) == HAL_OK);
}

/* ====================================================================== */
/* UART5 (Bluetooth)                                                       */
/* ====================================================================== */

/*
 * Infra_UART_Write
 *
 * Transmite el buffer por UART5 en modo polling. El resultado de la HAL
 * no se informa porque el driver Bluetooth no lo necesita.
 */
void Infra_UART_Write(uint8_t *data, uint16_t len)
{
  if (data == NULL || len == 0)
  {
    return;
  }

  HAL_UART_Transmit(&huart5, data, len, INFRA_UART_TX_TIMEOUT_MS);
}

/*
 * Infra_UART_Read
 *
 * Intenta recibir len bytes por UART5 con un tiempo de espera de 1 ms.
 * Si no llega nada, la HAL devuelve HAL_TIMEOUT y la función devuelve
 * false enseguida, por lo que puede llamarse en cada vuelta del lazo
 * principal sin bloquearlo.
 */
bool Infra_UART_Read(uint8_t *data, uint16_t len)
{
  if (data == NULL || len == 0)
  {
    return false;
  }

  return (HAL_UART_Receive(&huart5, data, len, INFRA_UART_RX_TIMEOUT_MS) == HAL_OK);
}

/* ====================================================================== */
/* ADC1 (humedad de suelo)                                                 */
/* ====================================================================== */

/*
 * Infra_ADC_Read
 *
 * Realiza una conversión única en modo polling:
 *   1. Arranca el ADC.
 *   2. Espera el fin de la conversión.
 *   3. Si terminó bien, lee el resultado de 12 bits.
 *   4. Detiene el ADC, haya salido bien o no, para dejarlo listo para
 *      la próxima lectura.
 * Si falla el arranque o la conversión, devuelve 0.
 */
uint16_t Infra_ADC_Read(void)
{
  uint16_t muestra = 0;

  if (HAL_ADC_Start(&hadc1) != HAL_OK)
  {
    return 0;
  }

  if (HAL_ADC_PollForConversion(&hadc1, INFRA_ADC_TIMEOUT_MS) == HAL_OK)
  {
    muestra = (uint16_t)HAL_ADC_GetValue(&hadc1);
  }

  HAL_ADC_Stop(&hadc1);
  return muestra;
}

/* ====================================================================== */
/* GPIO (relés y LEDs)                                                     */
/* ====================================================================== */

/*
 * Infra_GPIO_Write
 *
 * Convierte el puntero genérico al tipo de puerto de la HAL y el nivel
 * (0 / distinto de 0) al tipo GPIO_PinState, y escribe el pin. El
 * puntero llega como void * para que Driver_GPIO no dependa de la HAL.
 */
void Infra_GPIO_Write(void *port, uint16_t pin, uint8_t estado)
{
  GPIO_PinState estadoPin;

  if (port == NULL)
  {
    return;
  }

  estadoPin = (estado != 0) ? GPIO_PIN_SET : GPIO_PIN_RESET;
  HAL_GPIO_WritePin((GPIO_TypeDef *)port, pin, estadoPin);
}

/* ====================================================================== */
/* Temporización                                                           */
/* ====================================================================== */

/*
 * Infra_Delay
 *
 * Retardo bloqueante basado en el contador de SysTick, que la HAL
 * incrementa cada 1 ms.
 */
void Infra_Delay(uint32_t ms)
{
  HAL_Delay(ms);
}

/*
 * Infra_GetTick
 *
 * Devuelve el contador de milisegundos de la HAL. Es la base de tiempo
 * de todos los temporizadores no bloqueantes de Driver_Delay.
 */
uint32_t Infra_GetTick(void)
{
  return HAL_GetTick();
}
