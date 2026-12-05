/*
 * algo_task.cpp
 *
 *  Created on: 05-Dec-2026
 *      Author: ashish
 */
#include <math.h>
#include <atomic>
#include "FreeRTOS.h"
#include "queue.h"
#include "algo_task.hpp"

QueueHandle_t AlgoQ = NULL;
QueueHandle_t cliAlgoQ = NULL;

std::atomic<Algo_Out> cliAlgoRequest;

constexpr uint32_t expTimeMs = 500; // 5sec

inline float deg_to_rad(float deg_quantity)
{
	return deg_quantity * M_PI / 180;
}

void algo_task(void *arg)
{
	(void)arg;
	AlgoQ = xQueueCreate(5, sizeof(float)* NO_OF_AXIS * 2);
	if(AlgoQ == NULL)
	{
		while(1)
		vTaskDelay(pdMS_TO_TICKS(100));
	}

	cliAlgoQ = xQueueCreate(5, sizeof(float)* NO_OF_AXIS);

	uint32_t sampleCnt = 0;
	cliAlgoRequest.store(Algo_Out::none, std::memory_order_release);
	float recvBuffer[NO_OF_AXIS * 2] = {0.0f};// acc and gyro in same buffer

	manage_avg IntialAvg{0};
	float &gravityCompenstation = IntialAvg.acc[2];

	float orientRotMatrix[NO_OF_AXIS][NO_OF_AXIS] = {
		1, 0, 0,
		0, 1, 0,
		0, 0, 1
	};


	float roll = 0.0f, pitch = 0.0f, yaw =0.0f; // maintained in terms of radians
	float curVelocity[NO_OF_AXIS] = {0};

	float location[NO_OF_AXIS] = {0.0f};

	float oritentation[NO_OF_AXIS] = {0.0f};

	constexpr float delta_time = 0.01f;

	for(;;)
	{
		if(xQueueReceive(AlgoQ, recvBuffer, pdMS_TO_TICKS(10)) != pdPASS)
		{
			continue;
		}

		if(sampleCnt <= expTimeMs)
		{
			sampleCnt++;
			IntialAvg.add(recvBuffer);
		}
		else
		{

			float p,q,r; // w_x, w_y, w_z
			float acc[NO_OF_AXIS] = {
				recvBuffer[0], recvBuffer[1], recvBuffer[2],
			};

			float gyro[NO_OF_AXIS] = {
				recvBuffer[3], recvBuffer[4], recvBuffer[5],
			};

			// gyro bias removal
			p = gyro[0] - IntialAvg.gyro[0]; // x,
			q = gyro[1] - IntialAvg.gyro[1]; // y,
			r = gyro[2] - IntialAvg.gyro[2]; // y,

			// converting to radians/sec as data is coming in deg/sec
			p = deg_to_rad(p);
			q = deg_to_rad(q);
			r = deg_to_rad(r);

			for(uint8_t Iter = 0; Iter < NO_OF_AXIS; ++Iter)
			{
				gyro[Iter] = deg_to_rad(gyro[Iter]);
			}


			orientRotMatrix[0][1] = sinf(roll) * tanf(pitch);
			orientRotMatrix[0][2] = cosf(roll) * tanf(pitch);

			orientRotMatrix[1][1] = cosf(roll);
			orientRotMatrix[1][2] = -sinf(roll);

			orientRotMatrix[2][1] = sinf(roll) / cosf(pitch);
			orientRotMatrix[2][2] = cosf(roll) / cosf(pitch);


			// get delta roll, pitch and yaw
			float delta_roll  = p + q * orientRotMatrix[0][1] + r * orientRotMatrix[0][2];
			float delta_pitch = q * orientRotMatrix[1][1] + r * orientRotMatrix[1][2];
			float delta_yaw   = q * orientRotMatrix[2][1] + r * orientRotMatrix[2][2];

			roll = roll + delta_roll * delta_time;
			pitch = pitch + delta_pitch * delta_time;
			yaw = yaw + delta_yaw * delta_time;

			oritentation[0] = roll;
			oritentation[1] = pitch;
			oritentation[2] = yaw;

			if(cliAlgoQ != NULL && cliAlgoRequest.load(std::memory_order_acquire) == Algo_Out::orientation)
			{
				for (uint8_t axis = 0; axis < NO_OF_AXIS; ++axis)
				{
					oritentation[axis] *= 180 / M_PI;
				}
				xQueueSend(cliAlgoQ, oritentation, pdMS_TO_TICKS(5));
			}

			float sr = sinf(roll),  cr = cosf(roll);
			float sp = sinf(pitch), cp = cosf(pitch);
			float sy = sinf(yaw),   cy = cosf(yaw);

			float bodyToEarthRot[NO_OF_AXIS][NO_OF_AXIS] = {
			    { cy * cp,  cy * sp * sr - sy * cr,  cy * sp * cr + sy * sr },
			    { sy * cp,  sy * sp * sr + cy * cr,  sy * sp * cr - cy * sr },
			    { -sp,      cp * sr,                 cp * cr                }
			};

			float acc_earth[NO_OF_AXIS] = {
			    bodyToEarthRot[0][0] * acc[0] + bodyToEarthRot[0][1] * acc[1] + bodyToEarthRot[0][2] * acc[2],
			    bodyToEarthRot[1][0] * acc[0] + bodyToEarthRot[1][1] * acc[1] + bodyToEarthRot[1][2] * acc[2],
			    bodyToEarthRot[2][0] * acc[0] + bodyToEarthRot[2][1] * acc[1] + bodyToEarthRot[2][2] * acc[2]
			};

			constexpr float GRAVITY_G    = 1.0f;
			constexpr float GRAVITY_MPS2 = 9.80665f;

			// Pick '+' or '-' based on what acc_earth[2] reads in g when stationary & level:
			// If acc_earth[2] reads ~ +1.0f g at rest -> subtract GRAVITY_G:
			acc_earth[0] -= IntialAvg.acc[0];
			acc_earth[1] -= IntialAvg.acc[1];
			acc_earth[2] -= GRAVITY_G;
			// If acc_earth[2] reads ~ -1.0f g at rest -> add GRAVITY_G instead:
			// acc_earth[2] += GRAVITY_G;

			// Convert linear acceleration from g to m/s^2 for velocity (m/s) and location (m)
			float acc_linear_mps2[NO_OF_AXIS] = {
			    acc_earth[0] * GRAVITY_MPS2,
			    acc_earth[1] * GRAVITY_MPS2,
			    acc_earth[2] * GRAVITY_MPS2
			};

			for (uint8_t axis = 0; axis < NO_OF_AXIS; ++axis)
			{
			    curVelocity[axis] += acc_linear_mps2[axis] * delta_time; // m/s
			    location[axis]    += curVelocity[axis] * delta_time;    // m
			}

			if(cliAlgoQ != NULL)
			{
				if(cliAlgoRequest.load(std::memory_order_acquire) == Algo_Out::velocity)
				{
					xQueueSend(cliAlgoQ, curVelocity, pdMS_TO_TICKS(5));
				}
				else if(cliAlgoRequest.load(std::memory_order_acquire) == Algo_Out::location)
				{
					xQueueSend(cliAlgoQ, location, pdMS_TO_TICKS(5));
				}
				else if(cliAlgoRequest.load(std::memory_order_acquire) == Algo_Out::acceleration)
				{
					xQueueSend(cliAlgoQ, acc_linear_mps2, pdMS_TO_TICKS(5));
				}
			}
			//now rearranging the accelerometer orientation
//			float delta_roll  = p + q * orientRotMatrix[0][1] + r * orientRotMatrix[0][2];
//			float delta_pitch = q * orientRotMatrix[1][1] + r * orientRotMatrix[1][2];
//			float delta_yaw   = q * orientRotMatrix[2][1] + r * orientRotMatrix[2][2];
		}
	}
}
