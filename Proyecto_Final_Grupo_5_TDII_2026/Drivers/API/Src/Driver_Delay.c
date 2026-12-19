/*
 * Driver_Delay.c
 *
 * Implementación de temporizadores no bloqueantes. Cada instancia guarda
 * la marca de tiempo de inicio y la compara contra el contador del sistema,
 * obtenido mediante un callback, para decidir si el intervalo ya venció.
 *
 *  Created on: 25 NOV 2026
 *      Author: GRUPO 5_2026
 *      GUZMÁN CARDOSO MELANI
 *      SANCHEZ LUCIANA NATALÍ
 *      CAMPBELL SAMUEL
 *      PALACIOS FRANCO
 */

#include "Driver_Delay.h"
#include <stddef.h>

/*
 * Delay_Inicializar
 *
 * Guarda la duración y el callback de la base de tiempo, y deja el
 * temporizador detenido. La marca de inicio se toma recién cuando se
 * llama por primera vez a Delay_Leer().
 */
void Delay_Inicializar(delay_t *delay, tick_t duration, tick_get_fn tickFn)
{
  if (delay == NULL)
  {
    return;
  }

  delay->duration = duration;
  delay->running  = false;
  delay->getTick  = tickFn;
}

/*
 * Delay_Leer
 *
 * Funciona en dos casos:
 *
 *  - Temporizador detenido: toma la marca de tiempo actual, lo pone en
 *    marcha y devuelve false.
 *
 *  - Temporizador en marcha: calcula el tiempo transcurrido. Si alcanzó
 *    la duración, lo detiene y devuelve true; si no, devuelve false.
 *
 * Como al vencer queda detenido, la siguiente llamada lo vuelve a
 * arrancar; por eso, llamado en cada vuelta del lazo, se comporta como
 * un temporizador periódico.
 */
bool_t Delay_Leer(delay_t *delay)
{
  if (delay == NULL || delay->getTick == NULL)
  {
    return false;
  }

  if (delay->running)
  {
    /*
     * La resta se hace con enteros sin signo de 32 bits: cuando el
     * contador desborda (aprox. cada 49,7 días) el resultado sigue
     * siendo el tiempo transcurrido correcto.
     */
    if ((delay->getTick() - delay->startTime) >= delay->duration)
    {
      delay->running = false;
      return true;
    }
    return false;
  }
  else
  {
    delay->startTime = delay->getTick();
    delay->running   = true;
    return false;
  }
}

/*
 * Delay_Escribir
 *
 * Actualiza la duración y detiene el temporizador, de modo que la nueva
 * cuenta comience en la siguiente llamada a Delay_Leer().
 */
void Delay_Escribir(delay_t *delay, tick_t duration)
{
  if (delay == NULL)
  {
    return;
  }

  delay->duration = duration;
  delay->running  = false;
}

/*
 * Delay_Reset
 *
 * Detiene el temporizador conservando la duración configurada. Se usa,
 * por ejemplo, cuando un actuador se apaga y su cuenta deja de tener
 * sentido.
 */
void Delay_Reset(delay_t *delay)
{
  if (delay == NULL)
  {
    return;
  }

  delay->running = false;
}
