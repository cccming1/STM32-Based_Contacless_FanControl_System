/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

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

/* USER CODE BEGIN PV */
#define MS7620_ADDR (0x73 << 1)   // 注意要左移1位（HAL用8bit地址）
uint8_t MS7620_ReadGesture(void);

#define FAN_FWD_PIN GPIO_PIN_15  // 正转控制 PE15
#define FAN_FWD_PORT GPIOE
#define FAN_REV_PIN GPIO_PIN_10  // 反转控制 PE10
#define FAN_REV_PORT GPIOE

/* 风扇状态定义 */
typedef enum {
    FAN_OFF = 0,     // 停止
    FAN_FORWARD,     // 正转
    FAN_BACKWARD     // 反转
} Fan_State_t;

static Fan_State_t fan_state = FAN_OFF;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void UART1_Print(const char *s);
static void MS7620_WaitAndCheck(void);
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
  MX_USART1_UART_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  HAL_Delay(300);
  MS7620_WaitAndCheck();

  MS7620_Init();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
      static uint32_t count = 0;
      static uint32_t last_wave_time = 0;
      count++;

      // 读取手势
      uint8_t gesture = MS7620_ReadGesture();

      if (gesture == 1) {  // 检测到挥手
          uint32_t current_time = HAL_GetTick();

          // 防抖：两次挥手至少间隔1秒
          if(current_time - last_wave_time > 300) {
              UART1_Print(">>> WAVE! Toggling Fan <<<\r\n");

              // 切换风扇状态（停止->正转->反转->停止）
              Fan_Toggle();

              last_wave_time = current_time;
          } else {
              UART1_Print(">>> Wave too fast, ignored <<<\r\n");
          }
      }

      // 每5秒显示一次状态
      if(count % 25 == 0) {  // 25*200ms = 5秒
          const char* state_str[] = {"OFF", "FORWARD", "BACKWARD"};
          char msg[64];
          snprintf(msg, sizeof(msg), "[Status] Fan: %s\r\n", state_str[fan_state]);
          UART1_Print(msg);
      }

      HAL_Delay(50);
  }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  // 这里先留空也可以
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

static void UART1_Print(const char *s)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)s, strlen(s), HAL_MAX_DELAY);
}

void MS7620_WaitAndCheck(void)
{
    uint8_t addr = 0x73;
    HAL_StatusTypeDef ret;
    uint32_t start = HAL_GetTick();

    while (HAL_GetTick() - start < 2000)
    {
        ret = HAL_I2C_IsDeviceReady(&hi2c1, addr << 1, 1, 10);
        if (ret == HAL_OK)
        {
            char msg[64];
            snprintf(msg, sizeof(msg),
                     "MS7620 READY at 0x%02X, wait %lu ms\r\n",
                     addr, HAL_GetTick() - start);
            UART1_Print(msg);
            return;
        }
        HAL_Delay(10);
    }

    char msg[64];
    snprintf(msg, sizeof(msg),
             "MS7620 NOT ready after 2000ms, last ret = %d\r\n",
             ret);
    UART1_Print(msg);
}

void MS7620_Init(void)
{
    uint8_t v;

    // 1. 切换到Bank1并启用模块
    v = 0x01;
    HAL_I2C_Mem_Write(&hi2c1, MS7620_ADDR, 0xEF, I2C_MEMADD_SIZE_8BIT, &v, 1, 10);

    v = 0x01;
    HAL_I2C_Mem_Write(&hi2c1, MS7620_ADDR, 0x72, I2C_MEMADD_SIZE_8BIT, &v, 1, 10);

    // 2. 切换回Bank0
    v = 0x00;
    HAL_I2C_Mem_Write(&hi2c1, MS7620_ADDR, 0xEF, I2C_MEMADD_SIZE_8BIT, &v, 1, 10);

    // 3. 使能手势中断 - 只启用挥手！
    v = 0x01;  // bit0=1 启用挥手，其他位为0
    HAL_I2C_Mem_Write(&hi2c1, MS7620_ADDR, 0x42, I2C_MEMADD_SIZE_8BIT, &v, 1, 10);

    // 4. 重要！确保0x41寄存器是0（关闭前8种手势）
    v = 0x00;  // 关闭所有前8种手势
    HAL_I2C_Mem_Write(&hi2c1, MS7620_ADDR, 0x41, I2C_MEMADD_SIZE_8BIT, &v, 1, 10);

    UART1_Print("MS7620 Init OK (Gesture Enabled)\r\n");
}

HAL_StatusTypeDef MS7620_SetProximityMode(void)
{
    uint8_t v;

    // 确保在Bank0
    v = 0x00;
    if(HAL_I2C_Mem_Write(&hi2c1, MS7620_ADDR, 0xEF, I2C_MEMADD_SIZE_8BIT, &v, 1, 10) != HAL_OK)
        return HAL_ERROR;

    // 根据正点原子驱动，可能需要配置以下寄存器进入接近检测模式：
    // 1. 关闭手势检测（如果需要的话）
    // 2. 启用接近检测

    // 暂时先直接返回成功，后面需要根据具体寄存器配置
    return HAL_OK;
}

// 添加在 MS7620_ReadLight() 函数后面

uint8_t MS7620_ReadGesture(void)
{
    uint8_t gesture_flag1, gesture_flag2;

    // 确保在Bank0
    uint8_t bank = 0x00;
    HAL_I2C_Mem_Write(&hi2c1, MS7620_ADDR, 0xEF, I2C_MEMADD_SIZE_8BIT, &bank, 1, 10);

    // 读取手势标志寄存器
    HAL_I2C_Mem_Read(&hi2c1, MS7620_ADDR, 0x43, I2C_MEMADD_SIZE_8BIT, &gesture_flag1, 1, 100);
    HAL_I2C_Mem_Read(&hi2c1, MS7620_ADDR, 0x44, I2C_MEMADD_SIZE_8BIT, &gesture_flag2, 1, 100);

    // 调试输出：打印原始寄存器值
    char msg[64];
    snprintf(msg, sizeof(msg), "  Reg43=0x%02X, Reg44=0x%02X ", gesture_flag1, gesture_flag2);
    UART1_Print(msg);

    // 检测挥手（0x44的bit0）
    if (gesture_flag2 & 0x01) {
        return 1;  // 挥手检测到
    }

    return 0;  // 无手势
}

void Fan_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 使能GPIOE时钟
    __HAL_RCC_GPIOE_CLK_ENABLE();

    // 配置PE15（正转控制）
    GPIO_InitStruct.Pin = GPIO_PIN_15;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    // 配置PE10（反转控制）
    GPIO_InitStruct.Pin = GPIO_PIN_10;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    // 初始状态：两个引脚都低电平（停止）
    HAL_GPIO_WritePin(FAN_FWD_PORT, FAN_FWD_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(FAN_REV_PORT, FAN_REV_PIN, GPIO_PIN_RESET);

    fan_state = FAN_OFF;
    UART1_Print("Fan Control Initialized (PE15=FWD, PE10=REV)\r\n");
}

// 设置风扇状态
void Fan_SetState(Fan_State_t state)
{
    // 先停止当前状态
    HAL_GPIO_WritePin(FAN_FWD_PORT, FAN_FWD_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(FAN_REV_PORT, FAN_REV_PIN, GPIO_PIN_RESET);

    switch(state) {
        case FAN_OFF:
            // 两个引脚都为低（已经设置）
            fan_state = FAN_OFF;
            UART1_Print("[FAN] OFF\r\n");
            break;

        case FAN_FORWARD:
            // 正转：PE15=高, PE10=低
            HAL_GPIO_WritePin(FAN_FWD_PORT, FAN_FWD_PIN, GPIO_PIN_SET);
            HAL_GPIO_WritePin(FAN_REV_PORT, FAN_REV_PIN, GPIO_PIN_RESET);
            fan_state = FAN_FORWARD;
            UART1_Print("[FAN] FORWARD\r\n");
            break;

        case FAN_BACKWARD:
            // 反转：PE15=低, PE10=高
            HAL_GPIO_WritePin(FAN_FWD_PORT, FAN_FWD_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(FAN_REV_PORT, FAN_REV_PIN, GPIO_PIN_SET);
            fan_state = FAN_BACKWARD;
            UART1_Print("[FAN] BACKWARD\r\n");
            break;
    }
}

// 切换风扇状态（循环：停止->正转->反转->停止）
void Fan_Toggle(void)
{
    switch(fan_state) {
        case FAN_OFF:
            Fan_SetState(FAN_FORWARD);  // 停止 -> 正转
            break;
        case FAN_FORWARD:
            Fan_SetState(FAN_BACKWARD); // 正转 -> 反转
            break;
        case FAN_BACKWARD:
            Fan_SetState(FAN_OFF);      // 反转 -> 停止
            break;
    }
}

// 获取当前状态
Fan_State_t Fan_GetState(void)
{
    return fan_state;
}

// 快速停止
void Fan_Stop(void)
{
    Fan_SetState(FAN_OFF);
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
