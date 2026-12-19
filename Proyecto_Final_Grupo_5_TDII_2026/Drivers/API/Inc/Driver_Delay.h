/**
 * @file    Driver_Delay.h
 * @brief   Driver portable de temporizadores no bloqueantes.
 *
 * @details Permite medir intervalos de tiempo sin detener la ejecución del
 *          lazo principal, de modo que la Máquina de Estados Finitos (MEF)
 *          pueda seguir atendiendo otras tareas mientras transcurre el retardo.
 *          La base de tiempo se obtiene mediante un callback (por ejemplo,
 *          HAL_GetTick a través de la capa de infraestructura), por lo que el
 *          driver no depende de la HAL de ST.
 *
 * @author  GRUPO 5_2026:
 *          GUZMÁN CARDOSO MELANI,
 *          SANCHEZ LUCIANA NATALÍ,
 *          CAMPBELL SAMUEL,
 *          PALACIOS FRANCO
 * @date    25 NOV 2026
 */

#ifndef DRIVER_DELAY_H_
#define DRIVER_DELAY_H_

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief  Tipo para representar valores del contador de tiempo, en milisegundos.
 */
typedef uint32_t tick_t;

/**
 * @brief  Tipo booleano utilizado por la API del driver.
 */
typedef bool bool_t;

/**
 * @brief  Tipo de función callback que devuelve el contador de tiempo del sistema.
 * @retval tick_t Valor actual del contador, en milisegundos.
 */
typedef tick_t (*tick_get_fn)(void);

/**
 * @brief  Descriptor de un temporizador no bloqueante.
 */
typedef struct {
    tick_t      startTime;  /**< Marca de tiempo en la que comenzó el intervalo activo. */
    tick_t      duration;   /**< Duración configurada del retardo, en milisegundos. */
    bool_t      running;    /**< true si el temporizador está contando. */
    tick_get_fn getTick;    /**< Callback que provee la base de tiempo del sistema. */
} delay_t;

/**
 * @brief  Inicializa un temporizador no bloqueante.
 * @param  delay     Puntero a la instancia delay_t a inicializar.
 * @param  duration  Duración del retardo, en milisegundos.
 * @param  tickFn    Callback que devuelve el contador de tiempo actual.
 * @retval None
 * @note   El temporizador queda detenido; la cuenta comienza en la primera
 *         llamada a Delay_Leer().
 */
void Delay_Inicializar(delay_t *delay, tick_t duration, tick_get_fn tickFn);

/**
 * @brief  Evalúa, sin bloquear, si se cumplió el tiempo configurado.
 * @param  delay  Puntero a la instancia delay_t.
 * @retval true   Se cumplió la duración; el temporizador queda detenido.
 * @retval false  El tiempo todavía transcurre, o el temporizador acaba de arrancar.
 * @note   Si el temporizador está detenido, esta llamada lo arranca. Llamada
 *         en forma periódica, funciona como un temporizador cíclico.
 */
bool_t Delay_Leer(delay_t *delay);

/**
 * @brief  Cambia la duración del temporizador y lo deja detenido.
 * @param  delay     Puntero a la instancia delay_t.
 * @param  duration  Nueva duración, en milisegundos.
 * @retval None
 * @note   La nueva cuenta comienza en la siguiente llamada a Delay_Leer().
 */
void Delay_Escribir(delay_t *delay, tick_t duration);

/**
 * @brief  Detiene el temporizador sin modificar su duración.
 * @param  delay  Puntero a la instancia delay_t.
 * @retval None
 * @note   La próxima llamada a Delay_Leer() reinicia la cuenta desde cero.
 */
void Delay_Reset(delay_t *delay);

#endif /* DRIVER_DELAY_H_ */
