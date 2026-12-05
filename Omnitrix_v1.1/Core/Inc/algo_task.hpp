/*
 * algo_task.hpp
 *
 *  Created on: 05-Dec-2026
 *      Author: ashish
 */

#ifndef INC_ALGO_TASK_HPP_
#define INC_ALGO_TASK_HPP_

constexpr uint8_t NO_OF_AXIS = 3;

struct manage_avg {
private :
	float increment_avg(float cur_avg, uint32_t cur_no, float new_data)
	{
	    const float n_next = static_cast<float>(cur_no) + 1.0f; // debugger is stopping here again and again
	    return cur_avg + (new_data - cur_avg) / n_next;
	}
public:
	float acc[NO_OF_AXIS] = {0};
	float gyro[NO_OF_AXIS] = {0};
	uint32_t totalSamples = 0;

	void add(float samples[NO_OF_AXIS * 2]) // acc, gyro together
	{
		for(uint8_t Iter = 0; Iter < NO_OF_AXIS; ++Iter)
		{
			acc[Iter] = increment_avg(acc[Iter], totalSamples, samples[Iter]); // at first acc data
			gyro[Iter] = increment_avg(gyro[Iter], totalSamples, samples[NO_OF_AXIS + Iter]); // then gyro data
		}
		totalSamples++;
	}
};


enum class Algo_Out : uint8_t {
	none, // no request
	orientation, // no request
	acceleration, // m/s2
	velocity, // m/s2
	location, // m
};
void algo_task(void *arg);
#endif /* INC_ALGO_TASK_HPP_ */
