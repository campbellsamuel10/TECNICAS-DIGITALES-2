/* USER CODE BEGIN Header */
/*
 * main.c
 *
 * Sistema de control de invernadero - Grupo 5.
 *
 * Lógica de la aplicación: lectura de sensores (SHT30 y humedad de
 * suelo), visualización en LCD 16x2, telemetría y comandos por
 * Bluetooth, y control automático de bomba, ventilador y foco.
 *
 * Toda la configuración de la HAL (reloj y periféricos) está en
 * SysConfig.c; el acceso al hardware desde los drivers pasa por
 * Infraestructura.c.
 *
 *  Created on: 25 NOV 2026
 *      Author: GRUPO 5_2026
 *      GUZMÁN CARDOSO MELANI
 *      SANCHEZ LUCIANA NATALÍ
 *      CAMPBELL SAMUEL
 *      PALACIOS FRANCO
 */
/* USER CODE END Header */

#include "main.h"

/* USER CODE BEGIN Includes */
#include "SysConfig.h"
#include "Infraestructura.h"
#include "Driver_GPIO.h"
#include "Driver_LCD.h"
#include "Driver_Delay.h"
#include "Driver_SensorSuelo.h"
#include "Driver_SHT30.h"
#include "Driver_Bluetooth.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PTD */

/*
 * Etapas de la Máquina de Estados Finitos (MEF) del lazo principal.
 * En cada vuelta se ejecuta una sola etapa y se pasa a la siguiente,
 * en ciclo: BLUETOOTH -> SENSORES_LCD -> LOGICA_ENCENDIDO -> AUTO_APAGADO.
 */
typedef enum {
    ETAPA_BLUETOOTH = 0,
    ETAPA_SENSORES_LCD,
    ETAPA_LOGICA_ENCENDIDO,
    ETAPA_AUTO_APAGADO
} Etapa_t;

/* USER CODE END PTD */

/* USER CODE BEGIN PD */

/* Tiempos de muestreo y de activación, en milisegundos */
#define INTERVALO_LECTURA_MS      2000
#define DURACION_BOMBA_MS         3000
#define DURACION_VENTILADOR_MS    3000
#define DURACION_FOCO_MS          3000

/* Direcciones I2C de 7 bits de los dispositivos (se desplazan al usarlas) */
#define LCD_DIRECCION_I2C         0x27
#define SHT30_DIRECCION_I2C       0x44

/* Calibración del sensor de humedad de suelo (lecturas crudas del ADC) */
#define SUELO_ADC_SECO            4095
#define SUELO_ADC_MOJADO          950

/*
 * Setpoints de control. El apagado usa un margen (histéresis) para
 * evitar que el actuador se prenda y apague continuamente cerca del
 * umbral.
 */
#define SETPOINT_HUM_SUELO_MIN    20      /* Humedad de suelo (%) por debajo de la cual se riega */
#define HISTERESIS_HUM_SUELO      10      /* La bomba se apaga por encima de MIN + 10 % */
#define SETPOINT_TEMP_ALTA        32      /* Temperatura (°C) por encima de la cual se ventila */
#define SETPOINT_TEMP_BAJA        10      /* Temperatura (°C) por debajo de la cual se calefacciona */
#define HISTERESIS_TEMP_BAJA      5       /* El foco se apaga por encima de BAJA + 5 °C */

/* USER CODE END PD */

/* USER CODE BEGIN PV */

/* Actuadores de potencia (relés) y LEDs testigo de la Nucleo */
Actuador_t bombaAgua;
Actuador_t ventiladorExtractor;
Actuador_t focoIluminacion;
Actuador_t ledBomba;
Actuador_t ledVentilador;
Actuador_t ledFoco;

/* Sensores, display y comunicación */
SensorHumedad_t humedadSuelo;
SHT30_t         sensorAmbiental;
Bluetooth_t     moduloBluetooth;
LCD_t           displayLcd;

/* Temporizadores no bloqueantes */
delay_t temporizadorLectura;     /* Período de lectura de sensores (2 s) */
delay_t temporizadorBomba;       /* Tiempo extra de riego tras superar la histéresis (3 s) */
delay_t temporizadorVentilador;  /* Tiempo extra de ventilación (3 s) */
delay_t temporizadorFoco;        /* Tiempo extra de calefacción (3 s) */

/* Buffer para formatear las cadenas del LCD y la telemetría Bluetooth */
char tramaSalida[50];

/* USER CODE END PV */

/*
 * main
 *
 * 1. Configura el hardware (SysConfig).
 * 2. Inicializa los módulos de la aplicación inyectándoles las
 *    funciones de la capa de infraestructura.
 * 3. Hace una primera lectura de sensores, para que la lógica de
 *    control no arranque con valores en cero.
 * 4. Ejecuta la MEF en el lazo infinito.
 */
int main(void)
{
  /* Configuración de HAL, reloj y periféricos */
  SysConfig_Inicializar();

  /* USER CODE BEGIN 2 */

  /* Espera a que el LCD termine su propio encendido */
  Infra_Delay(1000);

  /* Display LCD 16x2 por I2C */
  LCD_Inicializar(&displayLcd, (LCD_DIRECCION_I2C << 1), Infra_I2C_Write, Infra_Delay);

  /* Sensor ambiental SHT30 por I2C */
  SHT30_Inicializar(&sensorAmbiental, (SHT30_DIRECCION_I2C << 1),
                    Infra_I2C_Write, Infra_I2C_Read, Infra_Delay);

  /* Sensor de humedad de suelo por ADC1 */
  SensorHumedad_Inicializar(&humedadSuelo, SUELO_ADC_SECO, SUELO_ADC_MOJADO, Infra_ADC_Read);

  /* Módulo Bluetooth HC-05 por UART5 */
  Bluetooth_Inicializar(&moduloBluetooth, Infra_UART_Write, Infra_UART_Read);

  /* Temporizadores */
  Delay_Inicializar(&temporizadorLectura,    INTERVALO_LECTURA_MS,   Infra_GetTick);
  Delay_Inicializar(&temporizadorBomba,      DURACION_BOMBA_MS,      Infra_GetTick);
  Delay_Inicializar(&temporizadorVentilador, DURACION_VENTILADOR_MS, Infra_GetTick);
  Delay_Inicializar(&temporizadorFoco,       DURACION_FOCO_MS,       Infra_GetTick);

  /* Mensaje de bienvenida */
  LCD_Limpiar(&displayLcd);
  LCD_Apuntar(&displayLcd, 0, 0);
  LCD_EnviarCadena(&displayLcd, "Grupo 5 ");
  LCD_Apuntar(&displayLcd, 1, 0);
  LCD_EnviarCadena(&displayLcd, "Sistema de riego");

  /* Relés (activos en bajo) y LEDs testigo (activos en alto), todos apagados */
  Actuador_Inicializar(&bombaAgua,           (void *)RELE_BOMBA_GPIO_Port,      RELE_BOMBA_Pin,      Infra_GPIO_Write, ACTUADOR_APAGADO, ACTIVO_BAJO);
  Actuador_Inicializar(&ventiladorExtractor, (void *)RELE_VENTILADOR_GPIO_Port, RELE_VENTILADOR_Pin, Infra_GPIO_Write, ACTUADOR_APAGADO, ACTIVO_BAJO);
  Actuador_Inicializar(&focoIluminacion,     (void *)RELE_FOCO_GPIO_Port,       RELE_FOCO_Pin,       Infra_GPIO_Write, ACTUADOR_APAGADO, ACTIVO_BAJO);

  Actuador_Inicializar(&ledBomba,      (void *)LD1_GPIO_Port, LD1_Pin, Infra_GPIO_Write, ACTUADOR_APAGADO, ACTIVO_ALTO);
  Actuador_Inicializar(&ledVentilador, (void *)LD2_GPIO_Port, LD2_Pin, Infra_GPIO_Write, ACTUADOR_APAGADO, ACTIVO_ALTO);
  Actuador_Inicializar(&ledFoco,       (void *)LD3_GPIO_Port, LD3_Pin, Infra_GPIO_Write, ACTUADOR_APAGADO, ACTIVO_ALTO);

  /*
   * Primera lectura de sensores. Sin ella, las variables valen 0 hasta
   * la primera lectura periódica (2 s después) y la lógica de control
   * encendería la bomba y el foco al arrancar.
   */
  SHT30_Leer(&sensorAmbiental);
  SensorHumedad_LeerPorcentaje(&humedadSuelo);

  Etapa_t estadoActualMef = ETAPA_BLUETOOTH;

  /* USER CODE END 2 */

  while (1)
  {
    /* USER CODE BEGIN 3 */

    switch (estadoActualMef)
    {
      /*
       * Etapa 1: comandos remotos por Bluetooth.
       * 'A' bomba, 'B' foco, 'C' ventilador. Cada comando invierte el
       * estado del actuador, actualiza su LED y prepara o detiene su
       * temporizador.
       */
      case ETAPA_BLUETOOTH:
      {
        uint8_t cmd = Bluetooth_Leer(&moduloBluetooth);

        if (cmd != 0)
        {
          Actuador_t *act      = NULL;
          Actuador_t *led      = NULL;
          delay_t    *timer    = NULL;
          uint32_t    duracion = 0;

          switch (cmd)
          {
            case 'A':
              act      = &bombaAgua;
              led      = &ledBomba;
              timer    = &temporizadorBomba;
              duracion = DURACION_BOMBA_MS;
              break;

            case 'B':
              act      = &focoIluminacion;
              led      = &ledFoco;
              timer    = &temporizadorFoco;
              duracion = DURACION_FOCO_MS;
              break;

            case 'C':
              act      = &ventiladorExtractor;
              led      = &ledVentilador;
              timer    = &temporizadorVentilador;
              duracion = DURACION_VENTILADOR_MS;
              break;

            default:
              /* Carácter no reconocido (por ejemplo '\r' o '\n'): se ignora */
              break;
          }

          if (act != NULL)
          {
            Actuador_Toggle(act);
            Actuador_UpdateLed(act, led);
            Actuador_UpdateTimer(act, timer, duracion);
          }
        }

        estadoActualMef = ETAPA_SENSORES_LCD;
        break;
      }

      /*
       * Etapa 2: cada INTERVALO_LECTURA_MS lee los sensores, actualiza
       * el LCD y envía la trama de telemetría "hum; temp; suelo;".
       */
      case ETAPA_SENSORES_LCD:
      {
        if (Delay_Leer(&temporizadorLectura))
        {
          SHT30_Leer(&sensorAmbiental);
          SensorHumedad_LeerPorcentaje(&humedadSuelo);

          LCD_Apuntar(&displayLcd, 0, 0);
          sprintf(tramaSalida, "T:%d C HA:%d%%   ", sensorAmbiental.temperatura, sensorAmbiental.humedad);
          LCD_EnviarCadena(&displayLcd, tramaSalida);

          LCD_Apuntar(&displayLcd, 1, 0);
          sprintf(tramaSalida, "Suelo: %d %%        ", humedadSuelo.humedadSuelo);
          LCD_EnviarCadena(&displayLcd, tramaSalida);

          sprintf(tramaSalida, " %d; %d; %d; \n", sensorAmbiental.humedad,
                  sensorAmbiental.temperatura, humedadSuelo.humedadSuelo);
          Bluetooth_Enviar(&moduloBluetooth, tramaSalida);
        }

        estadoActualMef = ETAPA_LOGICA_ENCENDIDO;
        break;
      }

      /*
       * Etapa 3: encendido automático. Cada actuador se enciende si su
       * variable cruza el setpoint y todavía estaba apagado.
       */
      case ETAPA_LOGICA_ENCENDIDO:
      {
        if (humedadSuelo.humedadSuelo < SETPOINT_HUM_SUELO_MIN &&
            bombaAgua.estadoActual == ACTUADOR_APAGADO)
        {
          Actuador_Set(&bombaAgua, ACTUADOR_ENCENDIDO);
          Actuador_UpdateLed(&bombaAgua, &ledBomba);
          Actuador_UpdateTimer(&bombaAgua, &temporizadorBomba, DURACION_BOMBA_MS);
        }

        if (sensorAmbiental.temperatura < SETPOINT_TEMP_BAJA &&
            focoIluminacion.estadoActual == ACTUADOR_APAGADO)
        {
          Actuador_Set(&focoIluminacion, ACTUADOR_ENCENDIDO);
          Actuador_UpdateLed(&focoIluminacion, &ledFoco);
          Actuador_UpdateTimer(&focoIluminacion, &temporizadorFoco, DURACION_FOCO_MS);
        }

        if (sensorAmbiental.temperatura > SETPOINT_TEMP_ALTA &&
            ventiladorExtractor.estadoActual == ACTUADOR_APAGADO)
        {
          Actuador_Set(&ventiladorExtractor, ACTUADOR_ENCENDIDO);
          Actuador_UpdateLed(&ventiladorExtractor, &ledVentilador);
          Actuador_UpdateTimer(&ventiladorExtractor, &temporizadorVentilador, DURACION_VENTILADOR_MS);
        }

        estadoActualMef = ETAPA_AUTO_APAGADO;
        break;
      }

      /*
       * Etapa 4: apagado automático. Un actuador encendido se apaga
       * cuando su variable supera el umbral de histéresis y, a partir de
       * ese momento, transcurre la duración de su temporizador.
       *
       * Por la evaluación en cortocircuito de &&, Delay_Leer() solo se
       * llama (y por lo tanto la cuenta solo arranca) cuando las dos
       * condiciones anteriores ya se cumplen.
       */
      case ETAPA_AUTO_APAGADO:
      {
        if (humedadSuelo.humedadSuelo > (SETPOINT_HUM_SUELO_MIN + HISTERESIS_HUM_SUELO) &&
            bombaAgua.estadoActual == ACTUADOR_ENCENDIDO &&
            Delay_Leer(&temporizadorBomba))
        {
          Actuador_Set(&bombaAgua, ACTUADOR_APAGADO);
          Actuador_UpdateLed(&bombaAgua, &ledBomba);
          Bluetooth_Enviar(&moduloBluetooth, ";;;Bomba: Auto-Off\n");
        }

        if (sensorAmbiental.temperatura > (SETPOINT_TEMP_BAJA + HISTERESIS_TEMP_BAJA) &&
            focoIluminacion.estadoActual == ACTUADOR_ENCENDIDO &&
            Delay_Leer(&temporizadorFoco))
        {
          Actuador_Set(&focoIluminacion, ACTUADOR_APAGADO);
          Actuador_UpdateLed(&focoIluminacion, &ledFoco);
          Bluetooth_Enviar(&moduloBluetooth, ";;;Foco: Auto-Off\n");
        }

        if (sensorAmbiental.temperatura < SETPOINT_TEMP_ALTA &&
            ventiladorExtractor.estadoActual == ACTUADOR_ENCENDIDO &&
            Delay_Leer(&temporizadorVentilador))
        {
          Actuador_Set(&ventiladorExtractor, ACTUADOR_APAGADO);
          Actuador_UpdateLed(&ventiladorExtractor, &ledVentilador);
          Bluetooth_Enviar(&moduloBluetooth, ";;;Ventilador: Auto-Off\n");
        }

        estadoActualMef = ETAPA_BLUETOOTH;
        break;
      }

      default:
      {
        /* Estado inválido: se reinicia el ciclo de la MEF */
        estadoActualMef = ETAPA_BLUETOOTH;
        break;
      }
    }

    /* USER CODE END 3 */
  }
}

/*
 * Error_Handler
 *
 * Se ejecuta cuando una función de la HAL informa un error durante la
 * configuración. Deshabilita las interrupciones y detiene el programa
 * en un lazo infinito para que el error pueda inspeccionarse con el
 * depurador. Debe quedar en main.c porque está declarada en main.h y la
 * usan SysConfig.c y stm32f4xx_hal_msp.c.
 */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
/*
 * assert_failed
 *
 * Solo se compila si USE_FULL_ASSERT está definido. La HAL la llama
 * cuando un parámetro no es válido, indicando archivo y línea.
 */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  (void)file;
  (void)line;
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
