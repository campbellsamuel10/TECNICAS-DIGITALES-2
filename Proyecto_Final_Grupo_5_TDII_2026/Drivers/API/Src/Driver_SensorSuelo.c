/*
 * Driver_SensorSuelo.c
 *
 * Implementación del driver del sensor analógico de humedad de suelo.
 * La lectura del ADC se obtiene mediante el callback guardado en la
 * instancia, y se convierte a porcentaje con un mapeo lineal entre los
 * valores de calibración seco y mojado.
 *
 *  Created on: 25 NOV 2026
 *      Author: GRUPO 5_2026
 *      GUZMÁN CARDOSO MELANI
 *      SANCHEZ LUCIANA NATALÍ
 *      CAMPBELL SAMUEL
 *      PALACIOS FRANCO
 */

#include "Driver_SensorSuelo.h"
#include <stddef.h>

/*
 * SensorHumedad_Inicializar
 *
 * Guarda los dos valores de calibración y el callback de lectura del
 * ADC. El último porcentaje calculado arranca en 0 hasta que se haga
 * la primera lectura.
 */
void SensorHumedad_Inicializar(SensorHumedad_t *sensor, uint16_t seco, uint16_t mojado, sensor_read_fn readFn)
{
  if (sensor == NULL)
  {
    return;
  }

  sensor->val_seco     = seco;
  sensor->val_mojado   = mojado;
  sensor->humedadSuelo = 0;
  sensor->read         = readFn;
}

/*
 * SensorHumedad_LeerValorMedido
 *
 * Devuelve la lectura cruda del ADC llamando al callback. Si la
 * instancia o el callback no son válidos, devuelve 0.
 */
uint16_t SensorHumedad_LeerValorMedido(SensorHumedad_t *sensor)
{
  if (sensor != NULL && sensor->read != NULL)
  {
    return sensor->read();
  }

  return 0;
}

/*
 * SensorHumedad_LeerPorcentaje
 *
 * Convierte la lectura cruda en porcentaje de humedad en tres pasos:
 *
 *  1. Acota la lectura al rango de calibración [val_mojado, val_seco],
 *     para que valores fuera de rango den 0 % o 100 % en lugar de
 *     resultados sin sentido.
 *
 *  2. Verifica que la calibración sea válida (val_seco > val_mojado).
 *     Si no lo es, devuelve 0 para evitar una división por cero.
 *
 *  3. Aplica el mapeo lineal inverso (más cuentas = más seco):
 *
 *                     (val_seco - lectura) * 100
 *        humedad % = -----------------------------
 *                      (val_seco - val_mojado)
 *
 * Los cálculos se hacen en 32 bits para que la multiplicación por 100
 * no desborde. El resultado se guarda en la instancia y se devuelve.
 */
uint8_t SensorHumedad_LeerPorcentaje(SensorHumedad_t *sensor)
{
  uint32_t lecturaCruda;
  uint32_t numerador;
  uint32_t denominador;
  uint8_t  porcentaje;

  if (sensor == NULL)
  {
    return 0;
  }

  lecturaCruda = (uint32_t)SensorHumedad_LeerValorMedido(sensor);

  /* Paso 1: acotar la lectura al rango de calibración */
  if (lecturaCruda > (uint32_t)sensor->val_seco)
  {
    lecturaCruda = (uint32_t)sensor->val_seco;
  }
  if (lecturaCruda < (uint32_t)sensor->val_mojado)
  {
    lecturaCruda = (uint32_t)sensor->val_mojado;
  }

  /* Paso 2: calibración inválida, se evita la división por cero */
  if (sensor->val_seco <= sensor->val_mojado)
  {
    sensor->humedadSuelo = 0;
    return 0;
  }

  /* Paso 3: mapeo lineal inverso a porcentaje */
  denominador = (uint32_t)(sensor->val_seco - sensor->val_mojado);
  numerador   = (uint32_t)((uint32_t)sensor->val_seco - lecturaCruda) * 100;
  porcentaje  = (uint8_t)(numerador / denominador);

  if (porcentaje > 100)
  {
    porcentaje = 100;
  }

  sensor->humedadSuelo = porcentaje;
  return porcentaje;
}
