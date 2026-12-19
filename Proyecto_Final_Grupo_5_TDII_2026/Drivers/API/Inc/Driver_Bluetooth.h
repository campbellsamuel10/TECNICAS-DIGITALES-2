/**
 * @file    Driver_Bluetooth.h
 * @brief   Driver portable para el módulo Bluetooth HC-05 (telemetría y comandos).
 *
 * @details Este driver no depende de la HAL de ST: el acceso al hardware se
 *          realiza mediante funciones callback (inyección de dependencias)
 *          provistas por la capa de infraestructura. Permite enviar cadenas
 *          de texto (telemetría) y leer comandos de un byte sin bloquear la
 *          Máquina de Estados Finitos (MEF) del lazo principal.
 *
 * @author  GRUPO 5_2026:
 *          GUZMÁN CARDOSO MELANI,
 *          SANCHEZ LUCIANA NATALÍ,
 *          CAMPBELL SAMUEL,
 *          PALACIOS FRANCO
 * @date    25 NOV 2026
 */

#ifndef DRIVER_BLUETOOTH_H
#define DRIVER_BLUETOOTH_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief  Tipo de función callback para transmitir bytes por UART.
 * @param  data  Puntero al buffer de datos a transmitir.
 * @param  len   Cantidad de bytes a transmitir.
 * @retval None
 */
typedef void (*uart_write_fn)(uint8_t *data, uint16_t len);

/**
 * @brief  Tipo de función callback no bloqueante para recibir bytes por UART.
 * @param  data  Puntero al buffer donde se almacenan los bytes recibidos.
 * @param  len   Cantidad de bytes a leer.
 * @retval true  Se recibió un dato válido.
 * @retval false No hubo recepción dentro del tiempo de espera.
 */
typedef bool (*uart_read_fn)(uint8_t *data, uint16_t len);

/**
 * @brief  Descriptor de instancia del módulo Bluetooth.
 */
typedef struct {
    uart_write_fn write;  /**< Callback de transmisión hacia la capa de infraestructura. */
    uart_read_fn  read;   /**< Callback de recepción desde la capa de infraestructura. */
} Bluetooth_t;

/**
 * @brief  Inicializa la instancia del módulo Bluetooth y envía un aviso de inicio.
 * @param  bt       Puntero a la instancia Bluetooth_t a inicializar.
 * @param  writeFn  Callback de escritura UART.
 * @param  readFn   Callback de lectura UART.
 * @retval None
 * @note   Si @p bt es NULL la función retorna sin hacer nada. El mensaje
 *         "Bluetooth Iniciado(LISTO)" solo se recibe si el celular ya está
 *         conectado al momento del arranque.
 */
void Bluetooth_Inicializar(Bluetooth_t *bt, uart_write_fn writeFn, uart_read_fn readFn);

/**
 * @brief  Transmite una cadena de caracteres terminada en '\0'.
 * @param  bt       Puntero a la instancia Bluetooth_t.
 * @param  mensaje  Cadena de texto o trama de telemetría a enviar.
 * @retval None
 * @note   La longitud se calcula con strlen(); el carácter '\0' no se transmite.
 */
void Bluetooth_Enviar(Bluetooth_t *bt, char *mensaje);

/**
 * @brief  Intenta leer un byte recibido sin bloquear la MEF.
 * @param  bt  Puntero a la instancia Bluetooth_t.
 * @retval uint8_t Carácter o comando recibido ('A', 'B', 'C', ...),
 *                 o 0 si no hay datos disponibles.
 * @note   Debe llamarse periódicamente desde el lazo principal.
 */
uint8_t Bluetooth_Leer(Bluetooth_t *bt);

#endif /* DRIVER_BLUETOOTH_H */
