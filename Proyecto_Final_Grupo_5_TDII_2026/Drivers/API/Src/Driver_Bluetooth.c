/*
 * Driver_Bluetooth.c
 *
 * Implementación del driver portable para el módulo Bluetooth HC-05.
 * Toda la comunicación con el hardware se delega en los callbacks
 * guardados en la instancia Bluetooth_t, por lo que este archivo no
 * incluye ninguna cabecera de la HAL de ST.
 *
 *  Created on: 25 NOV 2026
 *      Author: GRUPO 5_2026
 *      GUZMÁN CARDOSO MELANI
 *      SANCHEZ LUCIANA NATALÍ
 *      CAMPBELL SAMUEL
 *      PALACIOS FRANCO
 */

#include "Driver_Bluetooth.h"
#include <string.h>
#include <stddef.h>

/*
 * Bluetooth_Inicializar
 *
 * Guarda en la instancia los callbacks de escritura y lectura UART.
 * Si el callback de escritura es válido, envía un mensaje de aviso
 * para indicar que el módulo quedó listo.
 *
 * Las comprobaciones contra NULL actúan como "freno de seguridad":
 * si un puntero no es válido, la función sale limpiamente en lugar
 * de provocar un HardFault.
 */
void Bluetooth_Inicializar(Bluetooth_t *bt, uart_write_fn writeFn, uart_read_fn readFn)
{
  if (bt == NULL)
  {
    return;
  }

  bt->write = writeFn;
  bt->read  = readFn;

  if (bt->write != NULL)
  {
    Bluetooth_Enviar(bt, "Bluetooth Iniciado(LISTO)\n");
  }
}

/*
 * Bluetooth_Enviar
 *
 * Calcula la longitud de la cadena con strlen() y la transmite completa
 * mediante el callback de escritura. Solo se transmite si la instancia,
 * el callback y la cadena son válidos.
 */
void Bluetooth_Enviar(Bluetooth_t *bt, char *mensaje)
{
  if (bt != NULL && bt->write != NULL && mensaje != NULL)
  {
    bt->write((uint8_t *)mensaje, (uint16_t)strlen(mensaje));
  }
}

/*
 * Bluetooth_Leer
 *
 * Solicita un único byte al callback de lectura. El callback está
 * implementado con un tiempo de espera muy corto en la capa de
 * infraestructura, por lo que esta función no bloquea la MEF.
 *
 * Si no se recibió nada (o la instancia no es válida) devuelve 0,
 * valor que el lazo principal interpreta como "sin comando".
 */
uint8_t Bluetooth_Leer(Bluetooth_t *bt)
{
  uint8_t dato = 0;

  if (bt != NULL && bt->read != NULL)
  {
    if (bt->read(&dato, 1) == true)
    {
      return dato;
    }
  }

  return 0;
}
