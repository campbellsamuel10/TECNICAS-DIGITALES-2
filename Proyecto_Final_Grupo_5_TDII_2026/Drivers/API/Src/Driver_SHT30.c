/*
 * Driver_SHT30.c
 *
 * Implementación del driver del sensor SHT30. Cada medición consiste en
 * enviar un comando por I2C, esperar a que el sensor convierta, leer los
 * 6 bytes de respuesta y aplicar las ecuaciones de la hoja de datos.
 *
 *  Created on: 25 NOV 2026
 *      Author: GRUPO 5_2026
 *      GUZMÁN CARDOSO MELANI
 *      SANCHEZ LUCIANA NATALÍ
 *      CAMPBELL SAMUEL
 *      PALACIOS FRANCO
 */

#include "Driver_SHT30.h"
#include <stddef.h>

/*
 * Tiempo de espera para la conversión interna. Con alta repetibilidad
 * la hoja de datos indica un máximo de 15,5 ms; se usan 20 ms de margen.
 */
#define SHT30_TIEMPO_CONVERSION_MS  20

/*
 * Cantidad de bytes de la respuesta:
 * [T_MSB, T_LSB, CRC_T, RH_MSB, RH_LSB, CRC_RH]
 */
#define SHT30_BYTES_RESPUESTA       6

/*
 * SHT30_Inicializar
 *
 * Guarda la dirección I2C y los callbacks en la instancia, y deja las
 * mediciones en 0. No envía nada al sensor: la primera comunicación se
 * produce en SHT30_Leer().
 */
void SHT30_Inicializar(SHT30_t *dev, uint8_t addr, sht_write_fn writeFn, sht_read_fn readFn, sht_delay_fn delayFn)
{
  if (dev == NULL)
  {
    return;
  }

  dev->address     = addr;
  dev->write       = writeFn;
  dev->read        = readFn;
  dev->delay       = delayFn;
  dev->temperatura = 0;
  dev->humedad     = 0;
}

/*
 * SHT30_Leer
 *
 * Realiza una medición completa en cuatro pasos:
 *
 *  1. Envía el comando 0x2400 (medición única, alta repetibilidad, sin
 *     clock stretching). Sin clock stretching el sensor no retiene el
 *     bus mientras mide, por eso hay que esperar antes de leer.
 *
 *  2. Espera el tiempo de conversión.
 *
 *  3. Lee los 6 bytes de respuesta. Los bytes de CRC (posiciones 2 y 5)
 *     se reciben pero no se verifican.
 *
 *  4. Une cada par de bytes en un valor de 16 bits y aplica las
 *     ecuaciones de la hoja de datos del SHT3x:
 *
 *        T  [°C]  = -45 + 175 * (valor_crudo / 65535)
 *        RH [%HR] =       100 * (valor_crudo / 65535)
 *
 *     La humedad se acota a 0..100 % y ambos resultados se redondean al
 *     entero más cercano (sumando o restando 0,5 según el signo).
 *
 * Si falla cualquier paso, devuelve false sin modificar los valores
 * guardados, de modo que el programa sigue mostrando la última lectura
 * válida.
 */
bool SHT30_Leer(SHT30_t *dev)
{
  uint8_t  comando[2];
  uint8_t  tramaRx[SHT30_BYTES_RESPUESTA];
  uint16_t tempCruda;
  uint16_t humCruda;
  float    tempCalculada;
  float    humCalculada;

  if (dev == NULL || dev->write == NULL || dev->read == NULL || dev->delay == NULL)
  {
    return false;
  }

  /* Paso 1: enviar el comando de medición */
  comando[0] = SHT30_CMD_MSB;
  comando[1] = SHT30_CMD_LSB;

  if (dev->write(dev->address, comando, 2) == false)
  {
    return false;
  }

  /* Paso 2: esperar la conversión */
  dev->delay(SHT30_TIEMPO_CONVERSION_MS);

  /* Paso 3: leer la respuesta */
  if (dev->read(dev->address, tramaRx, SHT30_BYTES_RESPUESTA) == false)
  {
    return false;
  }

  /* Paso 4: reconstruir los valores de 16 bits y convertirlos */
  tempCruda = (uint16_t)(((uint16_t)tramaRx[0] << 8) | (uint16_t)tramaRx[1]);
  humCruda  = (uint16_t)(((uint16_t)tramaRx[3] << 8) | (uint16_t)tramaRx[4]);

  /*
   * Las constantes llevan sufijo 'f' para que todo el cálculo se haga
   * en float simple, que la FPU del Cortex-M4 resuelve por hardware.
   * Sin el sufijo serían double y se calcularían por software.
   */
  tempCalculada = -45.0f + (175.0f * ((float)tempCruda / 65535.0f));
  humCalculada  = 100.0f * ((float)humCruda / 65535.0f);

  if (humCalculada < 0.0f)
  {
    humCalculada = 0.0f;
  }
  else if (humCalculada > 100.0f)
  {
    humCalculada = 100.0f;
  }

  dev->temperatura = (int)(tempCalculada + ((tempCalculada >= 0.0f) ? 0.5f : -0.5f));
  dev->humedad     = (int)(humCalculada + 0.5f);

  return true;
}
