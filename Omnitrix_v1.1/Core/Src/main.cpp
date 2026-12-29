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
#include "dma.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "usb_device.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <i2c.h>
#include <stdio.h>
#include "FreeRTOS.h"
#include "SEGGER_SYSVIEW.h"
#include "queue.h"
#include "task.h"
#include "semphr.h"

#include "UartIO.h"
#include "debug_swd.h"
#include "InterfaceStream.h"

#include "gc9a01a_spi.hpp"
#include "Omnitrix.hpp"
#include "cpp_mutex.hpp"

#include "algo_task.hpp"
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
extern volatile xQueueHandle User_Uart_Queue;
UartIO UartPort(UART_INSTANCE::USART1_INST);
UsbCdcIO UsbCdcHandle;
DEBUG_SWD swdIO;
InterfaceStream debugIO(swdIO);

GC9A01A tft(
	hspi1,
	SPI1_CS_GPIO_Port,
	SPI1_CS_Pin,
	DataCmd_GPIO_Port,
	DataCmd_Pin,
	LCD_RESET_GPIO_Port,
	LCD_RESET_Pin

);

Time local_time;
FreeRtosMutex timeMutex;

extern volatile xQueueHandle CliToIpcQueue;
void imu_task(void *pvParameters);

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void setting_task(void*);
/* USER CODE BEGIN PFP */
extern void cli_task(void *Arguments);
extern void gui_task(void *Arguments);
extern void ipc_task(void *);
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


	// 1. Force priority grouping FIRST so the system registers it
	HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_DMA_Init();
	MX_SPI1_Init();
	MX_USART1_UART_Init();
	MX_USB_DEVICE_Init();
	MX_TIM2_Init();
	MX_SPI2_Init();

	/* USER CODE BEGIN 2 */
	HAL_I2C_DeInit(&hi2c1);
	MX_I2C1_Init();
//	MX_USART2_UART_Init();

//	UsbCdcHandle.init(NULL);
	HAL_TIM_Base_Start(&htim2); // Used for CPU Monitoring Live RUN Time Use

	// 2. Initialize SystemView BEFORE making ANY FreeRTOS OS object calls
//    SEGGER_SYSVIEW_Conf();

	// 3. Now it is completely safe to create your queues
	User_Uart_Queue = xQueueCreate(50, sizeof(char));

	UartPort.init(User_Uart_Queue);

	// 4. Create your C++ tasks
	xTaskCreate(cli_task, "Uart CLI Task", 700, &UartPort,
			tskIDLE_PRIORITY + 3, NULL);

	xTaskCreate(cli_task, "USB CDC CLI Task", 800, &UsbCdcHandle,
			tskIDLE_PRIORITY + 3, NULL);

	xTaskCreate(gui_task, "Display Task", 2048, NULL,
			tskIDLE_PRIORITY + 3, NULL);

	xTaskCreate(imu_task, "IMU Task", 700, NULL, tskIDLE_PRIORITY + 2, NULL);

	xTaskCreate(algo_task, "ALGO Task", 512, NULL, tskIDLE_PRIORITY + 2, NULL);
	// 5. Start trace recording right before launching the scheduler
//    SEGGER_SYSVIEW_Start();

	vTaskStartScheduler();
	/* USER CODE END 2 */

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
void SystemClock_Config(void) {
	RCC_OscInitTypeDef RCC_OscInitStruct = { 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct = { 0 };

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
	RCC_OscInitStruct.PLL.PLLM = 4;
	RCC_OscInitStruct.PLL.PLLN = 168;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
	RCC_OscInitStruct.PLL.PLLQ = 7;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK) {
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */
/**
 * @brief  Period elapsed callback in non blocking mode
 * @note   This function is called  when TIM1 interrupt took place, inside
 * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
 * a global variable "uwTick" used as application time base.
 * @param  htim : TIM handle
 * @retval None
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	/* USER CODE BEGIN Callback 0 */

	/* USER CODE END Callback 0 */
	if (htim->Instance == TIM1) {
		HAL_IncTick();
	}
	/* USER CODE BEGIN Callback 1 */

	/* USER CODE END Callback 1 */
}

void set_time(const uint32_t Time) // as got from the wifi module
{
	const uint8_t Hr = Time / 10000;
	const uint8_t Min = (Time / 100) % 100;
	const uint8_t Sc = Time % 100;

	{
		std::lock_guard<FreeRtosMutex> lock(timeMutex);
		local_time.Hour = Hr;
		local_time.Min = Min;
		local_time.Sec = Sc ;
	}
}

void set_date(const uint32_t Date) // ddmmyyyy
{
	const uint8_t Day = Date / 1000000;
	const uint8_t Mn = (Date / 10000 ) % 100;
	const uint16_t Yr = Date % 10000;

	{
		std::lock_guard<FreeRtosMutex> lock(timeMutex);
		local_time.Day = Day;
		local_time.Month = Mn;
		local_time.Year = Yr;
	}
}

// Completed read_time function
void read_time(char *read_time_buf, size_t buf_size)
{
    if (read_time_buf == nullptr || buf_size == 0) {
        return;
    }

    // 1. Thread-safe snapshot of local_time
    uint8_t  hr, min, sec;
    uint8_t  day, month;
    uint16_t yr;

    {
        std::lock_guard<FreeRtosMutex> lock(timeMutex);
        hr    = local_time.Hour;
        min   = local_time.Min;
        sec   = local_time.Sec;
        day   = local_time.Day;
        month = local_time.Month;
        yr    = local_time.Year;
    }

    // 2. Format string safely outside the lock (HH:MM:SS)
    // Adjust format string depending on display requirement (e.g., "HH:MM:SS" or "HH:MM")
    snprintf(read_time_buf, buf_size, "Date:%02u:%02u:%04u\r\nTime%02u:%02u:%02u", day, month, yr, hr, min, sec);
}

/* -------------------------------------------------------------------------- */
/*                            UART IRQ Handler                                */
/* -------------------------------------------------------------------------- */

/* -- USART1 Interrupt Service Routine -- */
/* Called when a new byte arrives on USART1. Reads the byte and places it into the CLI queue. */
extern "C" void USART1_IRQHandler(void)
{
    UartPort.handle_isr();
}

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	UartPort.print("error handler\r\n");
//  __disable_irq();
	while (1) {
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
