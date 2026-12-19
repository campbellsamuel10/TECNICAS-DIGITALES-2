/*
 * SysConfig.c
 *
 * Inicialización de bajo nivel del STM32F413ZH: HAL, reloj del sistema
 * y periféricos. El contenido de cada función MX_..._Init proviene del
 * código que CubeMX generaba en main.c, trasladado aquí sin cambios
 * para separar la configuración del hardware de la lógica de la
 * aplicación.
 *
 * Todas las funciones de configuración son static: desde afuera solo se
 * usa SysConfig_Inicializar(), que las llama en el orden correcto.
 *
 *  Created on: 17 DIC 2026
 *      Author: GRUPO 5_2026
 *      GUZMÁN CARDOSO MELANI
 *      SANCHEZ LUCIANA NATALÍ
 *      CAMPBELL SAMUEL
 *      PALACIOS FRANCO
 */

#include "SysConfig.h"

/*
 * Handles de los periféricos. Se definen aquí (antes estaban en main.c)
 * y se exportan con extern en SysConfig.h. Infraestructura.c y
 * stm32f4xx_hal_msp.c los usan desde sus propias declaraciones extern.
 */
ADC_HandleTypeDef  hadc1;
I2C_HandleTypeDef  hi2c1;
UART_HandleTypeDef huart5;
UART_HandleTypeDef huart3;

/* Prototipos de las funciones privadas de configuración */
static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_UART5_Init(void);

/*
 * SysConfig_Inicializar
 *
 * Punto de entrada único de la configuración del sistema:
 *
 *  1. HAL_Init(): reinicia los periféricos, inicializa la interfaz de
 *     la memoria Flash y configura SysTick para generar el tick de 1 ms.
 *  2. SystemClock_Config(): lleva el núcleo a 100 MHz.
 *  3. Inicializa los periféricos. GPIO va primero para que los relés
 *     queden apagados lo antes posible.
 */
void SysConfig_Inicializar(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_USART3_UART_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_UART5_Init();
}

/*
 * SystemClock_Config
 *
 * Configura el árbol de relojes a partir del HSE de 8 MHz que entrega
 * el MCO del ST-Link:
 *
 *   HSE 8 MHz / PLLM (4) = 2 MHz  -> entrada del VCO
 *   2 MHz * PLLN (100)   = 200 MHz -> salida del VCO
 *   200 MHz / PLLP (2)   = 100 MHz -> SYSCLK / HCLK
 *
 *   APB1 = HCLK / 2 = 50 MHz  (límite del bus: 50 MHz)
 *   APB2 = HCLK / 1 = 100 MHz (límite del bus: 100 MHz)
 *
 * Se usa la escala 1 del regulador de tensión y 3 estados de espera de
 * la Flash, que es lo que exige la hoja de datos para 100 MHz a 3,3 V.
 */
static void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /* Oscilador externo y PLL */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM       = 4;
  RCC_OscInitStruct.PLL.PLLN       = 100;
  RCC_OscInitStruct.PLL.PLLP       = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ       = 8;
  RCC_OscInitStruct.PLL.PLLR       = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /* Fuente de SYSCLK y divisores de los buses */
  RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                   | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/*
 * MX_ADC1_Init
 *
 * ADC1 en modo de conversión única disparada por software, resolución
 * de 12 bits y alineación a la derecha. Convierte el canal 3 (PA3),
 * donde está conectado el sensor de humedad de suelo.
 *
 * El watchdog analógico queda configurado sobre el mismo canal pero
 * con umbrales en 0 y sin interrupción, por lo que no interviene en el
 * funcionamiento.
 */
static void MX_ADC1_Init(void)
{
  ADC_AnalogWDGConfTypeDef AnalogWDGConfig = {0};
  ADC_ChannelConfTypeDef   sConfig         = {0};

  /* Parámetros generales del ADC */
  hadc1.Instance                   = ADC1;
  hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode          = DISABLE;
  hadc1.Init.ContinuousConvMode    = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion       = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /* Watchdog analógico (sin efecto: umbrales en 0 e interrupción deshabilitada) */
  AnalogWDGConfig.WatchdogMode  = ADC_ANALOGWATCHDOG_SINGLE_REG;
  AnalogWDGConfig.HighThreshold = 0;
  AnalogWDGConfig.LowThreshold  = 0;
  AnalogWDGConfig.Channel       = ADC_CHANNEL_3;
  AnalogWDGConfig.ITMode        = DISABLE;
  if (HAL_ADC_AnalogWDGConfig(&hadc1, &AnalogWDGConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* Canal regular: IN3 (PA3) en el primer lugar de la secuencia */
  sConfig.Channel      = ADC_CHANNEL_3;
  sConfig.Rank         = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

/*
 * MX_I2C1_Init
 *
 * I2C1 como maestro en modo rápido (400 kHz), direccionamiento de 7 bits.
 * En este bus están el adaptador del LCD (0x27) y el SHT30 (0x44).
 * Los pines (PB8 SCL, PB9 SDA) se configuran en stm32f4xx_hal_msp.c.
 */
static void MX_I2C1_Init(void)
{
  hi2c1.Instance             = I2C1;
  hi2c1.Init.ClockSpeed      = 400000;
  hi2c1.Init.DutyCycle       = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1     = 0;
  hi2c1.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2     = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
}

/*
 * MX_UART5_Init
 *
 * UART5 para el módulo Bluetooth HC-05: 115200 baudios, 8 bits de
 * datos, sin paridad, 1 bit de parada, sin control de flujo. La
 * velocidad debe coincidir con la configurada en el HC-05.
 * Los pines (PB6 TX, PB5 RX) se configuran en stm32f4xx_hal_msp.c.
 */
static void MX_UART5_Init(void)
{
  huart5.Instance          = UART5;
  huart5.Init.BaudRate     = 115200;
  huart5.Init.WordLength   = UART_WORDLENGTH_8B;
  huart5.Init.StopBits     = UART_STOPBITS_1;
  huart5.Init.Parity       = UART_PARITY_NONE;
  huart5.Init.Mode         = UART_MODE_TX_RX;
  huart5.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
  huart5.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart5) != HAL_OK)
  {
    Error_Handler();
  }
}

/*
 * MX_USART3_UART_Init
 *
 * USART3 conectada al puerto COM virtual del ST-Link: 115200 8N1.
 * No la usa la aplicación; queda disponible para depuración por PC.
 * Los pines (PD8 TX, PD9 RX) se configuran en stm32f4xx_hal_msp.c.
 */
static void MX_USART3_UART_Init(void)
{
  huart3.Instance          = USART3;
  huart3.Init.BaudRate     = 115200;
  huart3.Init.WordLength   = UART_WORDLENGTH_8B;
  huart3.Init.StopBits     = UART_STOPBITS_1;
  huart3.Init.Parity       = UART_PARITY_NONE;
  huart3.Init.Mode         = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
}

/*
 * MX_GPIO_Init
 *
 * Habilita el reloj de los puertos usados y configura los pines de
 * propósito general:
 *
 *  - PF7, PF8, PF9 (relés de bomba, ventilador y foco): salida
 *    open-drain. El nivel se escribe en alto ANTES de configurar el pin
 *    como salida, para que el módulo de relés (activo bajo) no se active
 *    ni un instante durante el arranque.
 *  - PB0, PB7, PB14 (LEDs LD1, LD2, LD3 de la Nucleo): salida push-pull,
 *    arrancan apagados.
 *  - PC13 (pulsador de usuario): entrada con interrupción por flanco
 *    ascendente (la interrupción no está habilitada en el NVIC).
 *  - PG6 / PG7 y PA8-PA12: pines del USB OTG de la Nucleo, configurados
 *    por CubeMX según el perfil de la placa; la aplicación no los usa.
 */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Reloj de los puertos GPIO */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();

  /* Niveles iniciales: relés en alto (apagados), LEDs y USB en bajo */
  HAL_GPIO_WritePin(GPIOF, RELE_BOMBA_Pin | RELE_VENTILADOR_Pin | RELE_FOCO_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOB, LD1_Pin | LD3_Pin | LD2_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(USB_PowerSwitchOn_GPIO_Port, USB_PowerSwitchOn_Pin, GPIO_PIN_RESET);

  /* PC13: pulsador de usuario */
  GPIO_InitStruct.Pin  = USER_Btn_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(USER_Btn_GPIO_Port, &GPIO_InitStruct);

  /* PF7, PF8, PF9: relés en open-drain */
  GPIO_InitStruct.Pin   = RELE_BOMBA_Pin | RELE_VENTILADOR_Pin | RELE_FOCO_Pin;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /* PB0, PB7, PB14: LEDs de la Nucleo */
  GPIO_InitStruct.Pin   = LD1_Pin | LD3_Pin | LD2_Pin;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* PG6: habilitación de alimentación USB */
  GPIO_InitStruct.Pin   = USB_PowerSwitchOn_Pin;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(USB_PowerSwitchOn_GPIO_Port, &GPIO_InitStruct);

  /* PG7: indicador de sobrecorriente USB */
  GPIO_InitStruct.Pin  = USB_OverCurrent_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(USB_OverCurrent_GPIO_Port, &GPIO_InitStruct);

  /* PA8, PA10, PA11, PA12: señales del USB OTG FS */
  GPIO_InitStruct.Pin       = USB_SOF_Pin | USB_ID_Pin | USB_DM_Pin | USB_DP_Pin;
  GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull      = GPIO_NOPULL;
  GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF10_OTG_FS;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}
