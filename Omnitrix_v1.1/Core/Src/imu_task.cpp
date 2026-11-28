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

extern void FlushGpioNotifications();

imu::mpu6500 imu_sensor(hi2c1, imu::ACC_RANGE::RANGE_2G);

std::atomic<bool> printSamples;
QueueHandle_t cliPrintSampleQ;
TaskHandle_t xImuTaskHandle = NULL;

void imu_task(void *pvParameters)
{
    (void)pvParameters;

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

    HAL_NVIC_SetPriority(EXTI4_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);


    TickType_t last_wake = xTaskGetTickCount();
    std::array<float, imu::NO_OF_AXIS> acc_out;
    std::array<float, imu::NO_OF_AXIS> gyro_out;
    BaseType_t xResult;
	uint32_t ulNotificationValue;

    for (;;)
    {
    	xResult = xTaskNotifyWait(0x00, 0x00, &ulNotificationValue, pdMS_TO_TICKS(100));
    	if(xResult != pdPASS)
    	{
    		continue;
    	}

    	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_SET);
        if (imu_sensor.sample_imu())
        {
        	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_RESET);
            imu_sensor.process_last_sample(acc_out, gyro_out);

            if(printSamples.load(std::memory_order_acquire))
            {
				float queueItem[imu::NO_OF_AXIS * 2] = {
						acc_out[0], acc_out[1], acc_out[2],
						gyro_out[0], gyro_out[1], gyro_out[2],
				};
				xQueueSend(cliPrintSampleQ, queueItem, pdMS_TO_TICKS(100));
            }
        }
    }
}

