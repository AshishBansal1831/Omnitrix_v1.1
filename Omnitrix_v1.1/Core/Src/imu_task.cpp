/*
 * imu_task.cpp
 *
 *  Created on: 26-Nov-2026
 *      Author: ashish
 */
#include <stdio.h>
#include "mpu6500.hpp"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "cpp_mutex.hpp"

imu::mpu6500 imu_sensor(hi2c1, imu::ACC_RANGE::RANGE_2G);

bool printSamples = false;
FreeRtosMutex printSampleMtx;
QueueHandle_t cliPrintSampleQ;

void imu_task(void *pvParameters)
{
    (void)pvParameters;

    // Wait briefly if power rails / peripherals need settling after scheduler start
    while (!imu_sensor.init())
    {
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    printSampleMtx.init();
    cliPrintSampleQ = xQueueCreate(5, sizeof(float) * imu::NO_OF_AXIS * 2);

    if(cliPrintSampleQ == NULL)
    {
    	while(1)
    	vTaskDelay(pdMS_TO_TICKS(100));
    }

    TickType_t last_wake = xTaskGetTickCount();
    std::array<float, imu::NO_OF_AXIS> acc_out;
    std::array<float, imu::NO_OF_AXIS> gyro_out;

    for (;;)
    {
		bool send = false;
        if (imu_sensor.sample_imu())
        {
            imu_sensor.process_last_sample(acc_out, gyro_out);

            // take mutex to check the flag in this round
            {
            	std::lock_guard<FreeRtosMutex> mutex(printSampleMtx);
            	if(printSamples)
            	{
            		send = true;
            	}
            }

            if(send)
            {
				float queueItem[imu::NO_OF_AXIS * 2] = {
						acc_out[0], acc_out[1], acc_out[2],
						gyro_out[0], gyro_out[1], gyro_out[2],
				};
				xQueueSend(cliPrintSampleQ, queueItem, pdMS_TO_TICKS(100));
            }
        }
        else
        {
        	printf("Ypp\r\n");
        }
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(10)); // 100 Hz cadence example
    }
}

