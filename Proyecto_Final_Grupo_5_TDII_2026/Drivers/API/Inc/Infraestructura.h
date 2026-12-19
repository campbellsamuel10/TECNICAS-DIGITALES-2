/**
 * @file    Infraestructura.h
 * @brief   Capa de infraestructura: puente entre los drivers portables y la HAL de ST.
 *
 * @details Este es el único módulo del proyecto que conoce el hardware
 *          concreto (handles de la HAL, periféricos y pines). Cada función
 *          tiene la firma exacta que esperan los callbacks de los drivers,
 *          de modo que se pasan directamente al inicializarlos:
 *
 *          | Función            | Periférico | Usada por                   |
 *          |--------------------|------------|-----------------------------|
 *          | Infra_I2C_Write    | I2C1       | Driver_LCD, Driver_SHT30    |
 *          | Infra_I2C_Read     | I2C1       | Driver_SHT30                |
 *          | Infra_UART_Write   | UART5      | Driver_Bluetooth            |
 *          | Infra_UART_Read    | UART5      | Driver_Bluetooth            |
 *          | Infra_GPIO_Write   | GPIO       | Driver_GPIO                 |
 *          | Infra_Delay        | SysTick    | Driver_LCD, Driver_SHT30    |
 *          | Infra_GetTick      | SysTick    | Driver_Delay                |
 *          | Infra_ADC_Read     | ADC1       | Driver_SensorSuelo          |
 *
 *          Para portar el proyecto a otro microcontrolador solo hay que
 *          reescribir este módulo; los drivers no cambian.
 *
 * @author  GRUPO 5_2026:
 *          GUZMÁN CARDOSO MELANI,
 *          SANCHEZ LUCIANA NATALÍ,
 *          CAMPBELL SAMUEL,
 *          PALACIOS FRANCO
 * @date    25 NOV 2026
 */

#ifndef INFRAESTRUCTURA_H_
#define INFRAESTRUCTURA_H_

#include <stdint.h>
#include <stdbool.h>

/* ---------------------------------------------------------------------- */
/* I2C1: display LCD 16x2 y sensor ambiental SHT30                         */
/* ---------------------------------------------------------------------- */

/**
 * @brief  Transmite bytes a un esclavo del bus I2C1.
 * @param  addr  Dirección I2C del esclavo, desplazada a la izquierda (ej.: 0x27 << 1).
 * @param  data  Puntero al buffer de bytes a enviar.
 * @param  len   Cantidad de bytes a transmitir.
 * @retval true  La transmisión fue exitosa.
 * @retval false Parámetros inválidos, el esclavo no respondió o se agotó el tiempo (100 ms).
 */
bool Infra_I2C_Write(uint8_t addr, uint8_t *data, uint16_t len);

/**
 * @brief  Recibe bytes desde un esclavo del bus I2C1.
 * @param  addr  Dirección I2C del esclavo, desplazada a la izquierda (ej.: 0x44 << 1).
 * @param  data  Puntero al buffer donde se guardan los bytes recibidos.
 * @param  len   Cantidad de bytes a leer.
 * @retval true  La recepción fue exitosa.
 * @retval false Parámetros inválidos, el esclavo no respondió o se agotó el tiempo (100 ms).
 */
bool Infra_I2C_Read(uint8_t addr, uint8_t *data, uint16_t len);

/* ---------------------------------------------------------------------- */
/* UART5: módulo Bluetooth HC-05 (telemetría y comandos)                   */
/* ---------------------------------------------------------------------- */

/**
 * @brief  Transmite bytes por UART5 hacia el módulo Bluetooth.
 * @param  data  Puntero al buffer a transmitir.
 * @param  len   Cantidad de bytes a transmitir.
 * @retval None
 * @note   Bloquea hasta terminar la transmisión, con un máximo de 100 ms.
 */
void Infra_UART_Write(uint8_t *data, uint16_t len);

/**
 * @brief  Intenta recibir bytes por UART5 sin bloquear el lazo principal.
 * @param  data  Puntero al buffer donde se guardan los bytes recibidos.
 * @param  len   Cantidad de bytes a leer.
 * @retval true  Se recibieron los bytes pedidos.
 * @retval false Parámetros inválidos o no llegó ningún dato en 1 ms.
 */
bool Infra_UART_Read(uint8_t *data, uint16_t len);

/* ---------------------------------------------------------------------- */
/* GPIO: relés de potencia y LEDs de estado                               */
/* ---------------------------------------------------------------------- */

/**
 * @brief  Escribe un nivel eléctrico en un pin de salida.
 * @param  port    Puntero al puerto GPIO (GPIO_TypeDef *), recibido como void *.
 * @param  pin     Máscara del pin a modificar.
 * @param  estado  Nivel a escribir: distinto de 0 = alto, 0 = bajo.
 * @retval None
 * @note   Recibe niveles eléctricos, no estados lógicos: la traducción
 *         según la polaridad la hace Driver_GPIO.
 */
void Infra_GPIO_Write(void *port, uint16_t pin, uint8_t estado);

/* ---------------------------------------------------------------------- */
/* Temporización del sistema (SysTick)                                     */
/* ---------------------------------------------------------------------- */

/**
 * @brief  Retardo bloqueante.
 * @param  ms  Duración del retardo, en milisegundos.
 * @retval None
 * @note   Detiene el programa durante todo el retardo: usar solo en
 *         inicializaciones o esperas cortas de los sensores.
 */
void Infra_Delay(uint32_t ms);

/**
 * @brief  Devuelve el tiempo transcurrido desde el arranque.
 * @retval uint32_t Milisegundos desde el inicio del firmware.
 * @note   El contador desborda aproximadamente cada 49,7 días.
 */
uint32_t Infra_GetTick(void);

/* ---------------------------------------------------------------------- */
/* ADC1: sensor de humedad de suelo                                        */
/* ---------------------------------------------------------------------- */

/**
 * @brief  Realiza una conversión del ADC1 y devuelve el valor crudo.
 * @retval uint16_t Lectura de 12 bits (0 a 4095), o 0 si la conversión falló.
 * @note   Convierte el canal configurado en el .ioc (ADC1_IN3, pin PA3).
 */
uint16_t Infra_ADC_Read(void);

#endif /* INFRAESTRUCTURA_H_ */
