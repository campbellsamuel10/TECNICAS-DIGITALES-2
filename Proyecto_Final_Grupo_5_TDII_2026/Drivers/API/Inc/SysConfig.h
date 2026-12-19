/**
 * @file    SysConfig.h
 * @brief   Configuración del sistema: reloj y periféricos del STM32F413ZH mediante la HAL.
 *
 * @details Reúne toda la inicialización de bajo nivel que CubeMX genera
 *          originalmente en main.c: HAL, reloj del sistema, GPIO, ADC1,
 *          I2C1, UART5 y USART3. De esta forma main.c queda dedicado
 *          exclusivamente a la lógica de la aplicación.
 *
 *          Resumen de la configuración:
 *          | Bloque  | Configuración                                          |
 *          |---------|--------------------------------------------------------|
 *          | Reloj   | HSE 8 MHz -> PLL -> SYSCLK 100 MHz, APB1 50 MHz, APB2 100 MHz |
 *          | GPIO    | PF7/PF8/PF9 relés (open-drain), PB0/PB7/PB14 LEDs       |
 *          | ADC1    | Canal 3 (PA3), 12 bits, conversión única por software  |
 *          | I2C1    | PB8 SCL / PB9 SDA, 400 kHz (LCD 16x2 y SHT30)           |
 *          | UART5   | PB6 TX / PB5 RX, 115200 8N1 (Bluetooth HC-05)           |
 *          | USART3  | PD8 TX / PD9 RX, 115200 8N1 (puerto virtual ST-Link)    |
 *
 * @warning Si se vuelve a generar código desde el archivo .ioc, CubeMX
 *          vuelve a escribir estas funciones en main.c y el proyecto deja
 *          de compilar por definiciones duplicadas. En ese caso hay que
 *          borrar de main.c las funciones y handles regenerados, o trasladar
 *          aquí los cambios hechos en el .ioc.
 *
 * @author  GRUPO 5_2026:
 *          GUZMÁN CARDOSO MELANI,
 *          SANCHEZ LUCIANA NATALÍ,
 *          CAMPBELL SAMUEL,
 *          PALACIOS FRANCO
 * @date    17 DIC 2026
 */

#ifndef SYSCONFIG_H_
#define SYSCONFIG_H_

#include "main.h"

/** @brief Handle del ADC1 (sensor de humedad de suelo). */
extern ADC_HandleTypeDef  hadc1;

/** @brief Handle del I2C1 (display LCD 16x2 y sensor SHT30). */
extern I2C_HandleTypeDef  hi2c1;

/** @brief Handle de la UART5 (módulo Bluetooth HC-05). */
extern UART_HandleTypeDef huart5;

/** @brief Handle de la USART3 (puerto COM virtual del ST-Link, depuración). */
extern UART_HandleTypeDef huart3;

/**
 * @brief  Inicializa la HAL, el reloj del sistema y todos los periféricos.
 * @retval None
 * @note   Debe ser la primera llamada de main(). Ejecuta, en orden:
 *         HAL_Init, configuración del reloj, GPIO, USART3, ADC1, I2C1 y UART5.
 *         Ante cualquier falla de la HAL se llama a Error_Handler().
 */
void SysConfig_Inicializar(void);

#endif /* SYSCONFIG_H_ */
