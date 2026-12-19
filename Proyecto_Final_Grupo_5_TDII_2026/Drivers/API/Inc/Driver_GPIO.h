/**
 * @file    Driver_GPIO.h
 * @brief   Driver portable de salidas digitales (actuadores y LEDs).
 *
 * @details Modela cada salida digital como un objeto Actuador_t que guarda
 *          su puerto, su pin, su estado lógico y su polaridad de activación.
 *          La escritura física se delega en un callback provisto por la capa
 *          de infraestructura, por lo que el driver no depende de la HAL de ST.
 *
 *          El resto del programa trabaja siempre con lógica positiva
 *          (ACTUADOR_ENCENDIDO / ACTUADOR_APAGADO); el driver traduce ese
 *          estado lógico al nivel eléctrico que corresponde según la
 *          polaridad (ACTIVO_ALTO / ACTIVO_BAJO).
 *
 * @author  GRUPO 5_2026:
 *          GUZMÁN CARDOSO MELANI,
 *          SANCHEZ LUCIANA NATALÍ,
 *          CAMPBELL SAMUEL,
 *          PALACIOS FRANCO
 * @date    25 NOV 2026
 */

#ifndef DRIVER_GPIO_H_
#define DRIVER_GPIO_H_

#include "Driver_Delay.h"
#include <stdint.h>
#include <stdbool.h>

/** @brief Estado lógico: actuador apagado. */
#define ACTUADOR_APAGADO      0U

/** @brief Estado lógico: actuador encendido. */
#define ACTUADOR_ENCENDIDO    1U

/** @brief Polaridad: el dispositivo se activa con nivel 0 (ej.: módulo de relés). */
#define ACTIVO_BAJO           0U

/** @brief Polaridad: el dispositivo se activa con nivel 1 (ej.: LEDs de la Nucleo). */
#define ACTIVO_ALTO           1U

/**
 * @brief  Tipo de función callback que escribe un nivel en un pin de salida.
 * @param  port    Puntero genérico al puerto (por ejemplo GPIOB, GPIOF).
 * @param  pin     Máscara del pin a modificar.
 * @param  estado  Nivel eléctrico a escribir: 1 (alto) o 0 (bajo).
 * @retval None
 */
typedef void (*gpio_write_fn)(void *port, uint16_t pin, uint8_t estado);

/**
 * @brief  Descriptor de una salida digital (relé, LED u otro actuador).
 */
typedef struct {
    void          *port;         /**< Puerto GPIO al que pertenece el pin. */
    uint16_t       pin;          /**< Máscara del pin dentro del puerto. */
    gpio_write_fn  write;        /**< Callback de escritura del nivel físico. */
    uint8_t        estadoActual; /**< Estado lógico actual: ACTUADOR_ENCENDIDO o ACTUADOR_APAGADO. */
    uint8_t        activoAlto;   /**< Polaridad de activación: ACTIVO_ALTO o ACTIVO_BAJO. */
} Actuador_t;

/**
 * @brief  Inicializa un actuador y escribe su estado inicial en el pin.
 * @param  dev            Puntero a la instancia Actuador_t a inicializar.
 * @param  port           Puerto GPIO del pin (por ejemplo RELE_BOMBA_GPIO_Port).
 * @param  pin            Máscara del pin (por ejemplo RELE_BOMBA_Pin).
 * @param  writeFn        Callback de escritura del nivel físico.
 * @param  estadoInicial  Estado lógico inicial: ACTUADOR_ENCENDIDO o ACTUADOR_APAGADO.
 * @param  activoAlto     Polaridad del hardware: ACTIVO_ALTO o ACTIVO_BAJO.
 * @retval None
 */
void Actuador_Inicializar(Actuador_t *dev, void *port, uint16_t pin,
                          gpio_write_fn writeFn, uint8_t estadoInicial,
                          uint8_t activoAlto);

/**
 * @brief  Enciende el actuador (estado lógico ACTUADOR_ENCENDIDO).
 * @param  dev  Puntero a la instancia Actuador_t.
 * @retval None
 */
void Actuador_On(Actuador_t *dev);

/**
 * @brief  Apaga el actuador (estado lógico ACTUADOR_APAGADO).
 * @param  dev  Puntero a la instancia Actuador_t.
 * @retval None
 */
void Actuador_Off(Actuador_t *dev);

/**
 * @brief  Invierte el estado lógico del actuador.
 * @param  dev  Puntero a la instancia Actuador_t.
 * @retval None
 */
void Actuador_Toggle(Actuador_t *dev);

/**
 * @brief  Lleva el actuador al estado lógico indicado.
 * @param  dev     Puntero a la instancia Actuador_t.
 * @param  estado  ACTUADOR_ENCENDIDO o ACTUADOR_APAGADO (cualquier valor
 *                 distinto de 0 se interpreta como encendido).
 * @retval None
 */
void Actuador_Set(Actuador_t *dev, uint8_t estado);

/**
 * @brief  Copia el estado lógico de un actuador a su LED testigo.
 * @param  act  Actuador cuyo estado se quiere reflejar.
 * @param  led  LED que indica el estado del actuador.
 * @retval None
 */
void Actuador_UpdateLed(Actuador_t *act, Actuador_t *led);

/**
 * @brief  Prepara o detiene el temporizador asociado a un actuador.
 * @param  dev         Actuador asociado al temporizador.
 * @param  timer       Temporizador no bloqueante del actuador.
 * @param  duracionMs  Duración a cargar si el actuador está encendido, en milisegundos.
 * @retval None
 * @note   Si el actuador está encendido, carga la duración y deja el
 *         temporizador listo para que la cuenta comience en la próxima
 *         llamada a Delay_Leer(). Si está apagado, lo detiene con Delay_Reset().
 *         Debe llamarse solo cuando el actuador cambia de estado.
 */
void Actuador_UpdateTimer(Actuador_t *dev, delay_t *timer, uint32_t duracionMs);

#endif /* DRIVER_GPIO_H_ */
