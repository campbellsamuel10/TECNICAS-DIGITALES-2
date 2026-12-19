/**
 * @file    Driver_SHT30.h
 * @brief   Driver portable para el sensor de temperatura y humedad ambiente SHT30 (I2C).
 *
 * @details Realiza mediciones únicas (single shot) de alta repetibilidad,
 *          sin estiramiento de reloj (clock stretching), y convierte los
 *          valores crudos a °C y %HR según las ecuaciones de la hoja de
 *          datos del SHT3x. Los resultados se guardan redondeados a enteros.
 *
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

#ifndef DRIVER_SHT30_H_
#define DRIVER_SHT30_H_

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief  Tipo de función callback para escribir bytes en el bus I2C.
 * @param  addr  Dirección I2C del sensor, desplazada a la izquierda (convención HAL).
 * @param  data  Puntero al buffer de bytes a transmitir.
 * @param  len   Cantidad de bytes a transmitir.
 * @retval true  La escritura fue exitosa.
 * @retval false Ocurrió un error en el bus I2C.
 */
typedef bool (*sht_write_fn)(uint8_t addr, uint8_t *data, uint16_t len);

/**
 * @brief  Tipo de función callback para leer bytes del bus I2C.
 * @param  addr  Dirección I2C del sensor, desplazada a la izquierda (convención HAL).
 * @param  data  Puntero al buffer donde se guardan los bytes recibidos.
 * @param  len   Cantidad de bytes a leer.
 * @retval true  La lectura fue exitosa.
 * @retval false Ocurrió un error en el bus I2C.
 */
typedef bool (*sht_read_fn)(uint8_t addr, uint8_t *data, uint16_t len);

/**
 * @brief  Tipo de función callback para retardos bloqueantes.
 * @param  ms  Duración del retardo, en milisegundos.
 * @retval None
 */
typedef void (*sht_delay_fn)(uint32_t ms);

/** @brief Byte alto del comando de medición única: alta repetibilidad, sin clock stretching (0x2400). */
#define SHT30_CMD_MSB   0x24U

/** @brief Byte bajo del comando de medición única: alta repetibilidad, sin clock stretching (0x2400). */
#define SHT30_CMD_LSB   0x00U

/**
 * @brief  Descriptor de instancia del sensor SHT30 (conectado a I2C1: PB8 SCL, PB9 SDA).
 */
typedef struct {
    int          temperatura;  /**< Última temperatura medida, en °C (redondeada a entero). */
    int          humedad;      /**< Última humedad relativa medida, en %HR (redondeada, 0 a 100). */
    uint8_t      address;      /**< Dirección I2C desplazada a la izquierda (ej.: 0x44 << 1). */
    sht_write_fn write;        /**< Callback de escritura I2C. */
    sht_read_fn  read;         /**< Callback de lectura I2C. */
    sht_delay_fn delay;        /**< Callback de retardo en milisegundos. */
} SHT30_t;

/**
 * @brief  Inicializa la instancia del sensor y pone las mediciones en 0.
 * @param  dev      Puntero a la instancia SHT30_t a inicializar.
 * @param  addr     Dirección I2C del sensor, desplazada a la izquierda
 *                  (0x44 << 1 con ADDR a GND, 0x45 << 1 con ADDR a VDD).
 * @param  writeFn  Callback de escritura I2C.
 * @param  readFn   Callback de lectura I2C.
 * @param  delayFn  Callback de retardo en milisegundos.
 * @retval None
 * @note   No se comunica con el sensor: temperatura y humedad valen 0
 *         hasta la primera llamada exitosa a SHT30_Leer().
 */
void SHT30_Inicializar(SHT30_t *dev, uint8_t addr, sht_write_fn writeFn, sht_read_fn readFn, sht_delay_fn delayFn);

/**
 * @brief  Realiza una medición completa y actualiza temperatura y humedad.
 * @param  dev  Puntero a la instancia SHT30_t.
 * @retval true  La medición se completó y los valores fueron actualizados.
 * @retval false Instancia o callbacks inválidos, o error en el bus I2C;
 *               en ese caso se conservan los valores anteriores.
 * @note   Función bloqueante: espera unos 20 ms a que el sensor termine
 *         la conversión. No verifica el CRC de los datos recibidos.
 */
bool SHT30_Leer(SHT30_t *dev);

#endif /* DRIVER_SHT30_H_ */
