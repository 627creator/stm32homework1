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

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN PV */
uint8_t  buf[2];     
int16_t  raw;        
int16_t  t;         
int32_t  milli;      
int32_t  d10;       
uint8_t  neg;       
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void OLED_Flush(void);
uint8_t fb[1024];
const uint8_t init_cmd[] = {
    0xAE,
    0xD5, 0x80,
    0xA8, 0x3F,
    0xD3, 0x00,
    0x40,
    0x8D, 0x14,
    0x20, 0x02,
    0xA1,
    0xC8,
    0xDA, 0x12,
    0x81, 0xCF,
    0xD9, 0xF1,
    0xDB, 0x40,
    0xA4,
    0xA6,
    0xAF
};
void OLED_Cmd(uint8_t c)
{
    uint8_t b[2];
    b[0] = 0x00;
    b[1] = c;
    HAL_I2C_Master_Transmit(&hi2c1, 0x78, b, 2, 100);
}

void OLED_Data(const uint8_t *p, uint16_t n)
{
    uint8_t  b[129];
    uint16_t i, chunk;

    while (n > 0)
    {
        chunk = (n > 128) ? 128 : n;
        b[0] = 0x40;
        for (i = 0; i < chunk; i++) b[i + 1] = p[i];
        HAL_I2C_Master_Transmit(&hi2c1, 0x78, b, chunk + 1, 100);
        p += chunk;
        n -= chunk;
    }
}


void OLED_Init(void)
{
    uint16_t i;

    for (i = 0; i < sizeof(init_cmd); i++)
    {
        OLED_Cmd(init_cmd[i]);
    }
    for (i = 0; i < sizeof(fb); i++) fb[i] = 0;
    OLED_Flush();
}

void OLED_Clear(void)
{
    uint16_t i;
    for (i = 0; i < sizeof(fb); i++) fb[i] = 0;
}

void OLED_Flush(void)
{
    uint8_t page;

    for (page = 0; page < 8; page++)
    {
        OLED_Cmd(0xB0 | page);
        OLED_Cmd(0x00);
        OLED_Cmd(0x10);
        OLED_Data(&fb[page * 128], 128);
    }
}

void OLED_FillRect(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1)
{
    uint8_t x, y;

    for (y = y0; y < y1; y++)
    {
        for (x = x0; x < x1; x++)
        {
            if (x < 128 && y < 64)
            {
                fb[(y / 8) * 128 + x] |= (uint8_t)(1 << (y % 8));
            }
        }
    }
}
#define DIG_W   22
#define DIG_H   36
#define SEG_T   4

const uint8_t seg_table[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66,
                                0x6D, 0x7D, 0x07, 0x7F, 0x6F };

void OLED_DrawDigit(uint8_t x, uint8_t y, uint8_t d)
{
    uint8_t s    = seg_table[d];
    uint8_t h2   = (uint8_t)(y + DIG_H / 2);
    uint8_t mid0 = (uint8_t)(h2 - SEG_T / 2);
    uint8_t mid1 = (uint8_t)(h2 + SEG_T / 2);

    if (s & 0x01) OLED_FillRect((uint8_t)(x + SEG_T), y, (uint8_t)(x + DIG_W - SEG_T), (uint8_t)(y + SEG_T));
    if (s & 0x02) OLED_FillRect((uint8_t)(x + DIG_W - SEG_T), (uint8_t)(y + SEG_T), (uint8_t)(x + DIG_W), mid0);
    if (s & 0x04) OLED_FillRect((uint8_t)(x + DIG_W - SEG_T), mid1, (uint8_t)(x + DIG_W), (uint8_t)(y + DIG_H - SEG_T));
    if (s & 0x08) OLED_FillRect((uint8_t)(x + SEG_T), (uint8_t)(y + DIG_H - SEG_T), (uint8_t)(x + DIG_W - SEG_T), (uint8_t)(y + DIG_H));
    if (s & 0x10) OLED_FillRect(x, mid1, (uint8_t)(x + SEG_T), (uint8_t)(y + DIG_H - SEG_T));
    if (s & 0x20) OLED_FillRect(x, (uint8_t)(y + SEG_T), (uint8_t)(x + SEG_T), mid0);
    if (s & 0x40) OLED_FillRect((uint8_t)(x + SEG_T), mid0, (uint8_t)(x + DIG_W - SEG_T), mid1);
}

void OLED_DrawDot(uint8_t x, uint8_t y)
{
    OLED_FillRect(x, (uint8_t)(y + DIG_H - 6), (uint8_t)(x + 6), (uint8_t)(y + DIG_H));
}

void OLED_DrawMinus(uint8_t x, uint8_t y)
{
    uint8_t my = (uint8_t)(y + DIG_H / 2 - 2);
    OLED_FillRect(x, my, (uint8_t)(x + 18), (uint8_t)(my + 4));
}

void OLED_DrawC(uint8_t x, uint8_t y)
{
    OLED_FillRect((uint8_t)(x + 3), y, (uint8_t)(x + 16), (uint8_t)(y + 3));
    OLED_FillRect(x, (uint8_t)(y + 3), (uint8_t)(x + 3), (uint8_t)(y + 33));
    OLED_FillRect((uint8_t)(x + 3), (uint8_t)(y + 33), (uint8_t)(x + 16), (uint8_t)(y + 36));
}

void OLED_ShowTemp(int32_t d10, uint8_t neg)
{
    uint8_t whole = (uint8_t)(d10 / 10);
    uint8_t frac  = (uint8_t)(d10 % 10);

    OLED_Clear();

    if (neg)
    {
        OLED_DrawMinus(2, 12);
    }
    else if (whole >= 100)
    {
        OLED_DrawDigit(2, 12, whole / 100);
    }

    if (whole >= 10)
    {
        OLED_DrawDigit(28, 12, (uint8_t)((whole / 10) % 10));
    }

    OLED_DrawDigit(54, 12, (uint8_t)(whole % 10));
    OLED_DrawDot(78, 12);
    OLED_DrawDigit(84, 12, frac);
    OLED_DrawC(110, 12);

    OLED_Flush();
}
void Show_Temp(void)
{
    if (HAL_I2C_Mem_Read(&hi2c1, 0x90, 0x00, I2C_MEMADD_SIZE_8BIT, buf, 2, 100) != HAL_OK)
    {
        return;
    }

    raw = (int16_t)((buf[0] << 8) | buf[1]);
    t   = raw >> 5;

    neg = 0;
    if (t < 0)
    {
        neg = 1;
        t = -t;
    }

    milli = (int32_t)t * 125;
    d10   = (milli + 50) / 100;

    OLED_ShowTemp(d10, neg);
}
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
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
OLED_Init();
OLED_ShowTemp(256, 0);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
 {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  Show_Temp();
  HAL_Delay(1000);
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5|GPIO_PIN_7, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA5 PA7 */
  GPIO_InitStruct.Pin = GPIO_PIN_5|GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
