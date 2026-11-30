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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>    /* printf */
#include <strings.h>  /* strcasecmp: compara o texto com "help" sem ligar para maiúsculas */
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
ADC_HandleTypeDef hadc1;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart2_tx;

/* USER CODE BEGIN PV */
uint8_t ui8_rxByte;                    /* a interrupção recebe 1 byte por vez aqui */
uint8_t ui8_rxBuf[RX_TAM];             /* os bytes vão sendo juntados aqui até formar a linha */
uint16_t R1ADC = 0, R2ADC = 0,R3ADC = 0,R4ADC = 0;
volatile uint16_t ui16_rxIdx = 0;      /* posição do próximo byte no buffer (volatile: muda na interrupção) */
volatile uint8_t ui8_linhaPronta = 0;  /* 1 = chegou \r ou \n, a linha está pronta para tratar */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */
static void trataLinhaRecebida(void);  /* protótipo: a função fica lá embaixo, no USER CODE 4 */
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
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  setvbuf(stdout, NULL, _IONBF, 0);              /* printf sai na hora, sem esperar o buffer encher */
  printf("Aula13 pronta (USART2 @ 115200)\r\n"); /* mensagem de partida no Supervisório */
  HAL_UART_Receive_IT(&huart2, &ui8_rxByte, 1);  /* liga a recepção: avisa por interrupção a cada 1 byte */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint32_t li_tempoAtual = 0;
  uint32_t ADC_tempoAtual = 0;
  HAL_TIM_Base_Init(&htim2);
  while (1)
  {
	  if (HAL_GetTick() - li_tempoAtual >= 500)
	      {
	        li_tempoAtual = HAL_GetTick();
	        //HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
	        // HAL_Delay(500);
	        //printf("oi");
	      }

	  /* A interrupção só junta os bytes; quem responde é o loop,
	     porque printf é lento e não pode rodar dentro da interrupção */
	  if (ui8_linhaPronta)
	  {
	    trataLinhaRecebida();
	  }
		  if (HAL_GetTick() - ADC_tempoAtual >= 1000)
		  {
		      ADC_tempoAtual = HAL_GetTick();

		      HAL_ADC_Start(&hadc1);
		      //if (HAL_ADC_PollForConversion(&hadc1, 100) == HAL_OK)
		          //R3ADC = HAL_ADC_GetValue(&hadc1);            /* rank 1: sensor de temperatura */
		      if (HAL_ADC_PollForConversion(&hadc1, 10000) == HAL_OK)
		          R4ADC = HAL_ADC_GetValue(&hadc1);          /* rank 2: VREFINT */
		      if (HAL_ADC_PollForConversion(&hadc1, 10000) == HAL_OK)
		    	  R2ADC = HAL_ADC_GetValue(&hadc1); /* rank 2: canal 0 */
		      if (HAL_ADC_PollForConversion(&hadc1, 10000) == HAL_OK)
		    	  R1ADC = HAL_ADC_GetValue(&hadc1);/* rank 2: canal 0  */
		      else{
		    	  printf("[%8lu] erro na leitura do ADC3\r\n", (unsigned long)ADC_tempoAtual);
		      }
		      if (R2ADC == 0)                                  /* poll falhou: evita dividir por zero */
		      {
		          printf("[%8lu] erro na leitura do ADC\r\n", (unsigned long)ADC_tempoAtual);
		      }
		      else
		      {
		          /* VREFINT lido + valor de calibração de fábrica -> VDDA real em mV */
		          uint32_t vdda_mV = __LL_ADC_CALC_VREFANALOG_VOLTAGE(R2ADC, LL_ADC_RESOLUTION_12B);

		          /* leitura do sensor + VDDA + calibração de fábrica -> °C (graus inteiros) */
		          int32_t temp_C = __LL_ADC_CALC_TEMPERATURE(vdda_mV, R1ADC, LL_ADC_RESOLUTION_12B);

		          printf("[%8lu] temp: raw=%4u -> %ld C | vrefint: raw=%4u -> VDDA=%lu mV\r\n",
		                 (unsigned long)ADC_tempoAtual,
		                 R1ADC, (long)temp_C,
		                 R2ADC, (unsigned long)vdda_mV);
		      }
		  }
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
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIGCONV_T2_TRGO;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 3;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_VREFINT;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_TEMPSENSOR;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 9999;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 1680;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */
  HAL_TIM_Base_Start_IT(&htim2);
  /* USER CODE END TIM2_Init 2 */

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
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream6_IRQn, 14, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream6_IRQn);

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

/* Redireciona o printf para a USART2: tudo que o printf escreve sai pela serial */
int _write(int file, char *ptr, int len)
{
	(void)file;
	HAL_UART_Transmit(&huart2, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);
	//HAL_UART_Transmit_DMA(&huart2, (uint8_t *)ptr, (uint16_t)len);
	return len;
}

/* Antiga c(): decide o que responder para a linha recebida. Roda no loop, nunca na interrupção */
static void trataLinhaRecebida(void){
	if(strcasecmp((char *)ui8_rxBuf, "help") == 0){    /* retorna 0 quando iguais; aceita help, HELP, Help... */
		printf("Comandos:\r\n  help - mostra esta lista\r\n  <texto> - devolve o texto\r\n");
	} else {
		printf("%s\r\n", (char *)ui8_rxBuf);           /* não é comando: eco do que chegou */
	}
	ui16_rxIdx = 0;        /* zera a posição primeiro... */
	ui8_linhaPronta = 0;   /* ...e só depois libera a interrupção para montar a próxima linha */
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if(htim == &htim2){
		HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
	}
	else{
		printf("1\r\n");
	}
}

/* USER CODE END 4 */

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
