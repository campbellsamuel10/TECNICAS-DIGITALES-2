/*
 * Driver_GPIO.c
 *
 * Implementación del driver de salidas digitales. Cada función trabaja
 * con el estado lógico del actuador (encendido/apagado) y lo traduce al
 * nivel eléctrico según la polaridad guardada en la instancia. La
 * escritura en el pin se delega en el callback write, por lo que este
 * archivo no incluye ninguna cabecera de la HAL de ST.
 *
 *  Created on: 25 NOV 2026
 *      Author: GRUPO 5_2026
 *      GUZMÁN CARDOSO MELANI
 *      SANCHEZ LUCIANA NATALÍ
 *      CAMPBELL SAMUEL
 *      PALACIOS FRANCO
 */

#include "Driver_GPIO.h"
#include <stddef.h>

/*
 * Actuador_Inicializar
 *
 * Guarda en la instancia el puerto, el pin, el callback de escritura,
 * el estado lógico inicial y la polaridad. Luego escribe en el pin el
 * nivel físico que corresponde a ese estado inicial, para que la salida
 * quede en un estado conocido desde el arranque.
 */
void Actuador_Inicializar(Actuador_t *dev, void *port, uint16_t pin,
                          gpio_write_fn writeFn, uint8_t estadoInicial,
                          uint8_t activoAlto)
{
    if (dev == NULL)
    {
        return;
    }

    dev->port         = port;
    dev->pin          = pin;
    dev->write        = writeFn;
    dev->estadoActual = estadoInicial;
    dev->activoAlto   = activoAlto;

    /*
     * Traducción de estado lógico a nivel físico:
     *  - ACTIVO_ALTO: el nivel coincide con el estado lógico.
     *  - ACTIVO_BAJO: el nivel es el inverso (encendido = 0).
     */
    uint8_t nivelFisico = activoAlto ? estadoInicial : !estadoInicial;

    if (dev->write != NULL)
    {
        dev->write(dev->port, dev->pin, nivelFisico);
    }
}

/*
 * Actuador_On
 *
 * Escribe el nivel que activa el dispositivo (1 si es activo alto,
 * 0 si es activo bajo) y registra el estado lógico como encendido.
 */
void Actuador_On(Actuador_t *dev)
{
    if (dev != NULL && dev->write != NULL)
    {
        uint8_t nivelFisico = dev->activoAlto ? 1U : 0U;
        dev->write(dev->port, dev->pin, nivelFisico);
        dev->estadoActual = ACTUADOR_ENCENDIDO;
    }
}

/*
 * Actuador_Off
 *
 * Escribe el nivel que desactiva el dispositivo (0 si es activo alto,
 * 1 si es activo bajo) y registra el estado lógico como apagado.
 */
void Actuador_Off(Actuador_t *dev)
{
    if (dev != NULL && dev->write != NULL)
    {
        uint8_t nivelFisico = dev->activoAlto ? 0U : 1U;
        dev->write(dev->port, dev->pin, nivelFisico);
        dev->estadoActual = ACTUADOR_APAGADO;
    }
}

/*
 * Actuador_Toggle
 *
 * Invierte primero el estado lógico y después escribe el nivel físico
 * correspondiente, aplicando la misma traducción por polaridad que en
 * Actuador_Inicializar().
 */
void Actuador_Toggle(Actuador_t *dev)
{
    if (dev != NULL && dev->write != NULL)
    {
        dev->estadoActual = !dev->estadoActual;

        uint8_t nivelFisico = dev->activoAlto ?
                              dev->estadoActual :
                              !dev->estadoActual;

        dev->write(dev->port, dev->pin, nivelFisico);
    }
}

/*
 * Actuador_Set
 *
 * Atajo para llevar el actuador a un estado lógico dado: cualquier valor
 * distinto de cero enciende, y cero apaga.
 */
void Actuador_Set(Actuador_t *dev, uint8_t estado)
{
    if (estado)
    {
        Actuador_On(dev);
    }
    else
    {
        Actuador_Off(dev);
    }
}

/*
 * Actuador_UpdateLed
 *
 * Hace que el LED testigo refleje el estado lógico del actuador. Como
 * ambos se manejan con lógica positiva, no importa que el relé sea
 * activo bajo y el LED activo alto: cada uno traduce su propio nivel.
 */
void Actuador_UpdateLed(Actuador_t *act, Actuador_t *led)
{
    if (act == NULL || led == NULL)
    {
        return;
    }

    if (act->estadoActual)
    {
        Actuador_On(led);
    }
    else
    {
        Actuador_Off(led);
    }
}

/*
 * Actuador_UpdateTimer
 *
 * Si el actuador quedó encendido, carga la duración en su temporizador
 * con Delay_Escribir(); la cuenta comenzará en la próxima llamada a
 * Delay_Leer(). Si quedó apagado, detiene el temporizador con
 * Delay_Reset() para que no quede una cuenta pendiente.
 *
 * Está pensada para llamarse solo cuando el actuador cambia de estado:
 * si se llamara en cada vuelta del lazo con el actuador encendido, el
 * temporizador se reiniciaría continuamente y nunca vencería.
 */
void Actuador_UpdateTimer(Actuador_t *dev, delay_t *timer, uint32_t duracionMs)
{
    if (dev == NULL || timer == NULL)
    {
        return;
    }

    if (dev->estadoActual)
    {
        Delay_Escribir(timer, duracionMs);
    }
    else
    {
        Delay_Reset(timer);
    }
}
