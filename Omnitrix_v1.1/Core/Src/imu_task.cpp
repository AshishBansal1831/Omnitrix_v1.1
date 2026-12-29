/*
 * imu_task.cpp
 *
 *  Created on: 26-Nov-2026
 *      Author: ashish
 */
//#include <stdio.h>
#include <atomic>
#include "mpu6500.hpp"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "cpp_mutex.hpp"
#include "imu_task.hpp"
#include "algo_task.hpp"


extern void FlushGpioNotifications();
extern QueueHandle_t AlgoQ;;

imu::mpu6500 imu_sensor(hi2c1, imu::ACC_RANGE::RANGE_2G);

std::atomic<imu_sampling_modes> printSamples;
QueueHandle_t cliPrintSampleQ;

std::atomic<bool> displaySample;
QueueHandle_t guiPrintSampleQ = nullptr; // 10Hz. Instaneous

TaskHandle_t xImuTaskHandle = NULL;

void imu_task(void *pvParameters)
{
    (void)pvParameters;
    manage_avg ImuAvgTotal;
    // Wait briefly if power rails / peripherals need settling after scheduler start
    while (!imu_sensor.init())
    {
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    xImuTaskHandle = xTaskGetCurrentTaskHandle();
    cliPrintSampleQ = xQueueCreate(5, sizeof(float) * imu::NO_OF_AXIS * 2);

    if(cliPrintSampleQ == NULL)
    {
    	while(1)
    	vTaskDelay(pdMS_TO_TICKS(100));
    }

    /*Configure GPIO pin : IMU_DRDY_EXTI_Pin */
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = IMU_DRDY_EXTI_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(IMU_DRDY_EXTI_GPIO_Port, &GPIO_InitStruct);

    HAL_NVIC_SetPriority(EXTI4_IRQn, 7, 0);
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);

    std::array<float, imu::NO_OF_AXIS> acc_out;
    std::array<float, imu::NO_OF_AXIS> gyro_out;

    BaseType_t xResult;
	uint32_t ulNotificationValue;
	uint32_t Tick = HAL_GetTick();
	uint32_t DisplayTick  = HAL_GetTick();

	constexpr uint32_t cliTaskSending = 1000/20; // 20Hz
	constexpr uint32_t guiTaskSending = 1000/40;

    for (;;)
    {
    	xResult = xTaskNotifyWait(0x00, 0xFFFFFFFF, &ulNotificationValue, pdMS_TO_TICKS(100));
    	if(xResult != pdPASS)
    	{
    		continue;
    	}

    	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_SET);
        if (imu_sensor.sample_imu())
        {
        	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_RESET);
            imu_sensor.process_last_sample(acc_out, gyro_out);

			float Item[imu::NO_OF_AXIS * 2] = {
				acc_out[0], acc_out[1], acc_out[2],
				gyro_out[0], gyro_out[1], gyro_out[2],
			};


			ImuAvgTotal.add(Item);

			float AvgQueueData[imu::NO_OF_AXIS * 2] = {
				ImuAvgTotal.acc[0], ImuAvgTotal.acc[1], ImuAvgTotal.acc[2],
				ImuAvgTotal.gyro[0], ImuAvgTotal.gyro[1], ImuAvgTotal.gyro[2],
			};

			if(AlgoQ != NULL)
			xQueueSend(AlgoQ, Item, pdMS_TO_TICKS(5));

            switch(printSamples.load(std::memory_order_acquire))
            {
            case imu_sampling_modes::current :
            	xQueueSend(cliPrintSampleQ, Item, pdMS_TO_TICKS(5));
            	break;

            case imu_sampling_modes::average :
            	xQueueSend(cliPrintSampleQ, AvgQueueData, pdMS_TO_TICKS(5));
				break;

            case imu_sampling_modes::sample_avg_20Hz :
            	if((HAL_GetTick() - Tick) >= cliTaskSending)
            	{
            		Tick = HAL_GetTick();
            		xQueueSend(cliPrintSampleQ, AvgQueueData, pdMS_TO_TICKS(5));
            	}
            	break;

            case imu_sampling_modes::none :
            	// nothing to be done for now
            	break;
            }

            if(displaySample.load(std::memory_order_acquire) && guiPrintSampleQ != nullptr)
            {
            	if((HAL_GetTick() - DisplayTick) >= guiTaskSending)
            	{
            		DisplayTick = HAL_GetTick();
					xQueueSend(guiPrintSampleQ, Item, pdMS_TO_TICKS(5));
            	}
            }
        }
        else
        {
        	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_RESET);
        }
    }
}

