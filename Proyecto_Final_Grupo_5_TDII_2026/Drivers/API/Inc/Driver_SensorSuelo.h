/**
 * @file    Driver_SensorSuelo.h
 * @brief   Driver portable para el sensor analógico de humedad de suelo.
 *
 * @details Convierte la lectura cruda del ADC en un porcentaje de humedad
 *          (0 a 100 %) mediante un mapeo lineal entre dos valores de
 *          calibración: la lectura con el sensor seco y la lectura con el
 *          sensor en sustrato saturado. En este tipo de sensor, una cuenta
 *          ADC más alta indica un suelo más seco.
 *
 *          La lectura del ADC se delega en un callback provisto por la capa
 *          de infraestructura, por lo que el driver no depende de la HAL de ST.
 *
 * @author  GRUPO 5_2026:
 *          GUZMÁN CARDOSO MELANI,
 *          SANCHEZ LUCIANA NATALÍ,
 *          CAMPBELL SAMUEL,
 *          PALACIOS FRANCO
 * @date    25 NOV 2026
 */

#ifndef DRIVER_SENSORSUELO_H_
#define DRIVER_SENSORSUELO_H_

#include <stdint.h>

/**
 * @brief  Tipo de función callback que devuelve una lectura cruda del ADC.
 * @retval uint16_t Valor convertido del canal (0 a 4095 con resolución de 12 bits).
 */
typedef uint16_t (*sensor_read_fn)(void);

/**
 * @brief  Descriptor de instancia del sensor de humedad de suelo.
 */
typedef struct {
    uint16_t       val_seco;      /**< Lectura ADC de calibración con el sensor seco (0 %). */
    uint16_t       val_mojado;    /**< Lectura ADC de calibración con el sustrato saturado (100 %). */
    uint8_t        humedadSuelo;  /**< Último porcentaje calculado (0 a 100 %). */
    sensor_read_fn read;          /**< Callback de lectura del ADC. */
} SensorHumedad_t;

/**
 * @brief  Inicializa la instancia del sensor con sus valores de calibración.
 * @param  sensor  Puntero a la instancia SensorHumedad_t a inicializar.
 * @param  seco    Lectura ADC con el sensor seco (por ejemplo, 4095).
 * @param  mojado  Lectura ADC con el sustrato saturado (por ejemplo, 950).
 * @param  readFn  Callback de lectura del ADC.
 * @retval None
 * @note   @p seco debe ser mayor que @p mojado; si no, el porcentaje
 *         calculado será siempre 0. El campo humedadSuelo arranca en 0
 *         hasta la primera llamada a SensorHumedad_LeerPorcentaje().
 */
void SensorHumedad_Inicializar(SensorHumedad_t *sensor, uint16_t seco, uint16_t mojado, sensor_read_fn readFn);

/**
 * @brief  Obtiene la lectura cruda del ADC.
 * @param  sensor  Puntero a la instancia SensorHumedad_t.
 * @retval uint16_t Lectura cruda del ADC, o 0 si la instancia o el callback no son válidos.
 * @note   Útil para calibrar: permite ver los valores reales en seco y en mojado.
 */
uint16_t SensorHumedad_LeerValorMedido(SensorHumedad_t *sensor);

/**
 * @brief  Lee el ADC, calcula el porcentaje de humedad y lo guarda en la instancia.
 * @param  sensor  Puntero a la instancia SensorHumedad_t.
 * @retval uint8_t Porcentaje de humedad del suelo (0 a 100 %).
 * @note   El resultado también queda guardado en sensor->humedadSuelo.
 *         Las lecturas fuera del rango de calibración se limitan a 0 % o 100 %.
 */
uint8_t SensorHumedad_LeerPorcentaje(SensorHumedad_t *sensor);

#endif /* DRIVER_SENSORSUELO_H_ */
