/*
 * imu_task.hpp
 *
 *  Created on: 02-Dec-2026
 *      Author: ashish
 */

#ifndef INC_IMU_TASK_HPP_
#define INC_IMU_TASK_HPP_


enum class imu_sampling_modes : uint8_t {
	none,
	current, //default
	average,
	sample_avg_20Hz
};


#endif /* INC_IMU_TASK_HPP_ */
