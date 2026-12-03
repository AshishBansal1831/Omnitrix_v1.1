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

struct manage_avg {
private :
	float increment_avg(float cur_avg, uint32_t cur_no, float new_data)
	{
	    const float n_next = static_cast<float>(cur_no) + 1.0f; // debugger is stopping here again and again
	    return cur_avg + (new_data - cur_avg) / n_next;
	}
public:
	float acc[imu::NO_OF_AXIS] = {0};
	float gyro[imu::NO_OF_AXIS] = {0};
	uint32_t totalSamples = 0;

	void add(float samples[imu::NO_OF_AXIS * 2]) // acc, gyro together
	{
		for(uint8_t Iter = 0; Iter < imu::NO_OF_AXIS; ++Iter)
		{
			acc[Iter] = increment_avg(acc[Iter], totalSamples, samples[Iter]); // at first acc data
			gyro[Iter] = increment_avg(gyro[Iter], totalSamples, samples[imu::NO_OF_AXIS + Iter]); // then gyro data
		}
		totalSamples++;
	}
};

extern void FlushGpioNotifications();

imu::mpu6500 imu_sensor(hi2c1, imu::ACC_RANGE::RANGE_2G);

std::atomic<imu_sampling_modes> printSamples;
QueueHandle_t cliPrintSampleQ;
QueueHandle_t guiPrintSampleQ; // 20Hz. Average

TaskHandle_t xImuTaskHandle = NULL;

void imu_task(void *pvParameters)
{
    (void)pvParameters;
    manage_avg ImuAvgTotal;
    bool init_done = false;

    // Wait briefly if power rails / peripherals need settling after scheduler start
    while (!imu_sensor.init())
    {
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    init_done = true;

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

    std::array<float, imu::NO_OF_AXIS> acc_out;
    std::array<float, imu::NO_OF_AXIS> gyro_out;
    BaseType_t xResult;
	uint32_t ulNotificationValue;
	uint32_t Tick = HAL_GetTick();

	constexpr uint32_t guiTaskSending = 1000/20; // 20Hz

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

            switch(printSamples.load(std::memory_order_acquire))
            {
            case imu_sampling_modes::current :
            	xQueueSend(cliPrintSampleQ, Item, pdMS_TO_TICKS(5));
            	break;

            case imu_sampling_modes::average :
            	xQueueSend(cliPrintSampleQ, AvgQueueData, pdMS_TO_TICKS(5));
				break;

            case imu_sampling_modes::sample_avg_20Hz :
            	if((HAL_GetTick() - Tick) >= guiTaskSending)
            	{
            		Tick = HAL_GetTick();
            		xQueueSend(cliPrintSampleQ, AvgQueueData, pdMS_TO_TICKS(5));
            	}
            	break;

            case imu_sampling_modes::none :
            	// nothing to be done for now
            	break;
            }
        }
        else
        {
        	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_RESET);
        }
    }
}

