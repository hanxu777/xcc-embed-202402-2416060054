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
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* 矩阵键盘诊断版（自动识别接线）：
 * 按键区丝印显示矩阵键盘接 PE0~PE6（行 PE0~PE3 / 列 PE4~PE6），
 * 同款板/教程也有用 PC0~PC6 的情况，故自动尝试 4 组组合，
 * 哪组能扫到按键就用哪组，无需手动改引脚。
 * 使用前请把按键区左上角 P8 拨码开关拨到"矩阵"档！ */
#define KEY_ROWS      4
#define KEY_COLS      3
#define KEY_COL_SHIFT 4                     /* 列线在 bit4~bit6，读后右移 4 位 */
#define KEY_COL_ALL   ((uint8_t)0x07)       /* 三列全高 = 无键按下 */

typedef struct
{
  GPIO_TypeDef *row_port;   /* 行线端口 */
  GPIO_TypeDef *col_port;   /* 列线端口 */
} KeyCombo;

static const KeyCombo key_combos[4] =
{
  {GPIOE, GPIOE},   /* 0: 行 PE0~PE3 / 列 PE4~PE6（丝印接法） */
  {GPIOC, GPIOC},   /* 1: 行 PC0~PC3 / 列 PC4~PC6 */
  {GPIOE, GPIOC},   /* 2: 行 PE0~PE3 / 列 PC4~PC6 */
  {GPIOC, GPIOE},   /* 3: 行 PC0~PC3 / 列 PE4~PE6 */
};

/* LED：板载 LED 接 PF0~PF7（共阳极，低电平点亮） */
#define LED_PORT  GPIOF
#define LED_ALL   (GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void LED_Init(void);
static void LED_All(uint8_t on);
static void LED_Blink(uint8_t times, uint16_t ms);
static uint8_t Key_Scan(void);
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
  /* USER CODE BEGIN 2 */
  LED_Init();
  LED_Blink(3, 300);          /* 上电自检：8 颗 LED 闪 3 次 = 程序正常运行 */
  LED_All(0);                  /* 自检完成后全灭 */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    if (Key_Scan())              /* 自动识别 4 组引脚组合，扫到任意有效按键 */
    {
      LED_Blink(1, 150);         /* 8 颗 LED 闪 1 次 = 按键被正确识别 */
    }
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) == HAL_OK)
  {
    /* 外部晶振 25MHz 起振正常，使用 HSE+PLL 168MHz，无需处理 */
  }
  else
  {
    /* 外部晶振异常（频率不对/未焊），自动回退内部 HSI 16MHz，保证程序能跑 */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = 16;
    RCC_OscInitStruct.PLL.PLLN = 336;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 4;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
      Error_Handler();
    }
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  /* PLL 时钟源已在上面 HAL_RCC_OscConfig 中按 HSE/HSI 分支正确设置 */
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/**
  * @brief  LED 初始化：PF0~PF7 推挽输出，初始全灭（共阳极，低电平点亮）
  * @note   放在用户代码区，CubeMX 重新生成工程时不会被覆盖
  */
static void LED_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOF_CLK_ENABLE();

  GPIO_InitStruct.Pin = LED_ALL;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);

  HAL_GPIO_WritePin(LED_PORT, LED_ALL, GPIO_PIN_SET);  /* 初始全灭（低电平点亮） */
}

/**
  * @brief  8 颗 LED 一起亮/灭
  * @param  on: 1=亮 0=灭
  */
static void LED_All(uint8_t on)
{
  HAL_GPIO_WritePin(LED_PORT, LED_ALL, on ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

/**
  * @brief  8 颗 LED 一起闪烁 times 次，用于上电自检与按键反馈
  */
static void LED_Blink(uint8_t times, uint16_t ms)
{
  uint8_t i;
  for (i = 0; i < times; i++)
  {
    LED_All(1);
    HAL_Delay(ms);
    LED_All(0);
    HAL_Delay(ms);
  }
}

/**
  * @brief  把某组组合的行/列引脚配置好：行=推挽输出(初始高)，列=输入上拉
  */
static void Key_Combo_Config(const KeyCombo *cb)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /* 行线：bit0~bit3 推挽输出，初始全部输出高 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(cb->row_port, &GPIO_InitStruct);
  HAL_GPIO_WritePin(cb->row_port, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_SET);

  /* 列线：bit4~bit6 输入上拉 */
  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(cb->col_port, &GPIO_InitStruct);
}

/**
  * @brief  3x4 矩阵键盘扫描（自动识别接线：依次尝试 4 组引脚组合）
  * @note   每组都先读列判断有无按键 -> 延时 10ms 消抖 -> 逐行拉低锁定行号。
  *         注意：HAL_GPIO_ReadPin 一次只能返回一个引脚的 0/1，
  *         不能直接读多位掩码，所以这里直接读 GPIO IDR 寄存器。
  * @retval 按键值 1~12（K1~K12），无按键返回 0
  */
static uint8_t Key_Scan(void)
{
  static uint8_t key_up = 1;      /* 上次按键是否已释放：1=已释放 */
  uint8_t key_val = 0;
  uint8_t k, col, row, c;

  for (k = 0; k < 4; k++)
  {
    const KeyCombo *cb = &key_combos[k];
    Key_Combo_Config(cb);         /* 配置当前组合的行/列引脚 */

    /* 1. 读列线（右移 4 位变成 bit0~bit2）：上拉输入常态全 1，
          任一列被拉低说明有键按下 */
    col = (uint8_t)((cb->col_port->IDR & (GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6)) >> KEY_COL_SHIFT);
    if (col != KEY_COL_ALL)
    {
      if (!key_up) return 0;      /* 长按中，不重复触发 */
      HAL_Delay(10);              /* 2. 延时消抖 */
      col = (uint8_t)((cb->col_port->IDR & (GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6)) >> KEY_COL_SHIFT);
      if (col == KEY_COL_ALL) break;   /* 抖动，结束本轮，下一轮再扫 */

      /* 3. 逐行拉低，锁定按键所在行 */
      for (row = 0; row < KEY_ROWS; row++)
      {
        HAL_GPIO_WritePin(cb->row_port, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_SET); /* 行线全高 */
        HAL_GPIO_WritePin(cb->row_port, (uint16_t)(GPIO_PIN_0 << row), GPIO_PIN_RESET);             /* 拉低当前行 */
        col = (uint8_t)((cb->col_port->IDR & (GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6)) >> KEY_COL_SHIFT);
        if (col != KEY_COL_ALL)   /* 本行有键按下 */
        {
          for (c = 0; c < KEY_COLS; c++)
          {
            if ((col & (0x01U << c)) == 0)   /* 该列为低 = 按下 */
            {
              key_val = (uint8_t)(c * KEY_ROWS + row + 1);   /* K1~K12 */
              break;
            }
          }
          break;
        }
      }
      HAL_GPIO_WritePin(cb->row_port, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_SET); /* 恢复行线全高 */
      key_up = 0;               /* 标记本次按下已处理，防止长按重复触发 */
      break;
    }
  }
  if (key_val == 0) key_up = 1; /* 本轮没有检测到任何按键 = 按键已全部释放 */
  return key_val;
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

#ifdef  USE_FULL_ASSERT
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
