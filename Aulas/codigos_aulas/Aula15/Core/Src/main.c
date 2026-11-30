/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>    /* printf */
#include <string.h>   /* strncpy */
#include <strings.h>  /* strcasecmp: compara o texto com "help" sem ligar para maiúsculas */
#include "ssd1306.h"  /* biblioteca OLED SSD1306 via I2C1 */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define RX_TAM 64     /* tamanho máximo da linha (63 caracteres + '\0') */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart2;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for myTaskBlink */
osThreadId_t myTaskBlinkHandle;
const osThreadAttr_t myTaskBlink_attributes = {
  .name = "myTaskBlink",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for myTaskUSART */
osThreadId_t myTaskUSARTHandle;
const osThreadAttr_t myTaskUSART_attributes = {
  .name = "myTaskUSART",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for myTaskI2C */
osThreadId_t myTaskI2CHandle;
const osThreadAttr_t myTaskI2C_attributes = {
  .name = "myTaskI2C",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* USER CODE BEGIN PV */

uint8_t ui8_rxByte;                    /* a interrupção recebe 1 byte por vez aqui */
uint8_t ui8_rxBuf[RX_TAM];             /* os bytes vão sendo juntados aqui até formar a linha */
uint16_t R1ADC = 0, R2ADC = 0,R3ADC = 0,R4ADC = 0;
volatile uint16_t ui16_rxIdx = 0;      /* posição do próximo byte no buffer (volatile: muda na interrupção) */
volatile uint8_t ui8_linhaPronta = 0;  /* 1 = chegou \r ou \n, a linha está pronta para tratar */
SSD1306_t oled;                        /* instância do OLED em RAM global (evita estourar stack do FreeRTOS) */
static char oledMsg[22] = "Aguardando UART..."; /* texto exibido na linha inferior do OLED */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);
void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);
void StartTask04(void *argument);

/* USER CODE BEGIN PFP */
static void u32_to_str(uint32_t val, char *out);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */


  setvbuf(stdout, NULL, _IONBF, 0);              /* printf sai na hora, sem esperar o buffer encher */
  //printf("Aula13 pronta (USART2 @ 115200)\r\n"); /* mensagem de partida no Supervisório */
  HAL_UART_Receive_IT(&huart2, &ui8_rxByte, 1);  /* liga a recepção: avisa por interrupção a cada 1 byte */


  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of myTaskBlink */
  myTaskBlinkHandle = osThreadNew(StartTask02, NULL, &myTaskBlink_attributes);

  /* creation of myTaskUSART */
  myTaskUSARTHandle = osThreadNew(StartTask03, NULL, &myTaskUSART_attributes);

  /* creation of myTaskI2C */
  myTaskI2CHandle = osThreadNew(StartTask04, NULL, &myTaskI2C_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */


/* Chamada pela HAL toda vez que 1 byte termina de chegar (efeito do HAL_UART_Receive_IT) */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
	if(huart == &huart2){                              /* garante que veio da USART2 */
		if(!ui8_linhaPronta){                          /* enquanto a linha anterior não for tratada, descarta */
			if(ui8_rxByte == '\r' || ui8_rxByte == '\n'){  /* fim de linha */
				if(ui16_rxIdx > 0){                    /* ignora linha vazia (o \n que vem depois do \r) */
					ui8_rxBuf[ui16_rxIdx] = '\0';      /* fecha a string para o strcasecmp/printf */
					ui8_linhaPronta = 1;               /* avisa o loop */
				}
			} else if(ui16_rxIdx < RX_TAM - 1){        /* ainda cabe (reserva 1 posição para o '\0') */
				ui8_rxBuf[ui16_rxIdx++] = ui8_rxByte;  /* guarda o byte e avança a posição */
			}                                          /* se não couber, o byte é perdido (linha truncada) */
		}
		HAL_UART_Receive_IT(&huart2, &ui8_rxByte, 1);  /* rearma: sem isso só recebe 1 byte e para */
	}
}

/* Chamada pela HAL quando dá erro na UART (ex.: overrun, byte chegou antes de ler o anterior).
   A HAL cancela a recepção no erro, então é preciso rearmar, senão a placa fica "surda" */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart){
	if(huart == &huart2){
		HAL_UART_Receive_IT(&huart2, &ui8_rxByte, 1);
	}
}

int _write(int file, char *ptr, int len)
{
	(void)file;
	HAL_UART_Transmit(&huart2, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);
	//HAL_UART_Transmit_DMA(&huart2, (uint8_t *)ptr, (uint16_t)len);
	return len;
}

/* Conversor leve uint32 -> string (evita alto consumo de stack de snprintf no FreeRTOS) */
static void u32_to_str(uint32_t val, char *out)
{
	char tmp[11];
	uint8_t i = 0U;

	if (val == 0U) {
		out[0] = '0';
		out[1] = '\0';
		return;
	}
	while (val > 0U && i < 10U) {
		tmp[i++] = (char)('0' + (val % 10U));
		val /= 10U;
	}
	uint8_t j = 0U;
	while (i > 0U) {
		out[j++] = tmp[--i];
	}
	out[j] = '\0';
}


/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartTask02 */
/**
* @brief Function implementing the myTaskBlink thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */
  /* Infinite loop */
  for(;;)
  {
	HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
    osDelay(1000);
  }
  /* USER CODE END StartTask02 */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the myTaskUSART thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
  /* Infinite loop */
  for(;;)
  {
	printf("oi");
    osDelay(1000);
  }
  /* USER CODE END StartTask03 */
}

/* USER CODE BEGIN Header_StartTask04 */
/**
* @brief Function implementing the myTaskI2C thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask04 */
void StartTask04(void *argument)
{
  /* USER CODE BEGIN StartTask04 */
  static char numBuf[12];
  uint32_t contador = 0U;
  uint8_t oledAddr = 0U;

  /* Tenta localizar e inicializar o display OLED (0x3C ou 0x3D) */
  while (!oled.initialized)
  {
    oledAddr = SSD1306_DetectAddress(&hi2c1);
    if (oledAddr == 0U) {
      oledAddr = SSD1306_I2C_ADDR;
    }

    if (SSD1306_Init(&oled, &hi2c1, oledAddr) == HAL_OK) {
      printf("OLED SSD1306 OK (addr 7-bit: 0x%02X)\r\n", oledAddr >> 1);
    } else {
      printf("OLED nao encontrado no I2C1 (PB8=SCL, PB9=SDA). Tentando novamente...\r\n");
      osDelay(2000);
    }
  }

  /* Infinite loop */
  for(;;)
  {
    /* Se chegou uma linha pela USART2, copia para mostrar no OLED */
    if (ui8_linhaPronta) {
      strncpy(oledMsg, (const char *)ui8_rxBuf, sizeof(oledMsg) - 1U);
      oledMsg[sizeof(oledMsg) - 1U] = '\0';
      ui16_rxIdx = 0U;
      ui8_linhaPronta = 0U;
    }

    SSD1306_Clear(&oled);

    /* Faixa de cabecalho invertida */
    SSD1306_FillRect(&oled, 0U, 0U, 128U, 12U, SSD1306_COLOR_WHITE);
    SSD1306_SetCursor(&oled, 16U, 2U);
    SSD1306_WriteString(&oled, "STM32F401RE OLED", 1U, SSD1306_COLOR_BLACK);

    /* Informacoes de status e contador */
    SSD1306_SetCursor(&oled, 2U, 16U);
    SSD1306_WriteString(&oled, "I2C1: PB8/PB9 OK", 1U, SSD1306_COLOR_WHITE);

    u32_to_str(contador, numBuf);
    SSD1306_SetCursor(&oled, 2U, 28U);
    SSD1306_WriteString(&oled, "Cont: ", 1U, SSD1306_COLOR_WHITE);
    SSD1306_WriteString(&oled, numBuf, 1U, SSD1306_COLOR_WHITE);

    /* Ultima mensagem recebida via USART2 */
    SSD1306_SetCursor(&oled, 2U, 40U);
    SSD1306_WriteString(&oled, oledMsg, 1U, SSD1306_COLOR_WHITE);

    /* Barra de progresso simples na base */
    uint16_t largura = (uint16_t)(((contador % 21U) * 120U) / 20U);
    SSD1306_DrawRect(&oled, 2U, 53U, 124U, 9U, SSD1306_COLOR_WHITE);
    if (largura > 0U) {
      SSD1306_FillRect(&oled, 4U, 55U, largura, 5U, SSD1306_COLOR_WHITE);
    }

    SSD1306_UpdateScreen(&oled);
    contador++;
    osDelay(500);
  }
  /* USER CODE END StartTask04 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
