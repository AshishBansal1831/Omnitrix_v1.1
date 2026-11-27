/*
 * mpu6500.cpp
 *
 *  Created on: 26-Nov-2026
 *      Author: ashish
 */

#include "mpu6500.hpp"

namespace imu {

	// private members of mpu6500
	bool mpu6500::write_reg(REG reg, uint8_t value)
	{
		if(HAL_I2C_Mem_Write(&handle_, static_cast<uint16_t>(MPU6500_I2C_ADDR), static_cast<uint16_t>(reg), I2C_MEMADD_SIZE_8BIT, &value, 1, HAL_MAX_DELAY) != HAL_OK)
		{
			return false;
		}
		return true;
	}

	bool mpu6500::read_reg(REG reg, uint8_t &value)
	{
		if(HAL_I2C_Mem_Read(&handle_, static_cast<uint16_t>(MPU6500_I2C_ADDR), static_cast<uint16_t>(reg), I2C_MEMADD_SIZE_8BIT, &value, 1, HAL_MAX_DELAY) != HAL_OK)
		{
			return false;
		}
		return true;
	}

	bool mpu6500::read_regs(REG start_reg, uint8_t *buf, size_t len) {
		if(HAL_I2C_Mem_Read(&handle_, static_cast<uint16_t>(MPU6500_I2C_ADDR), static_cast<uint16_t>(start_reg), I2C_MEMADD_SIZE_8BIT, buf, len, HAL_MAX_DELAY) != HAL_OK)
		{
			return false;
		}
		return true;
	}

	bool mpu6500::update_bits(REG reg, uint8_t clear_mask, uint8_t set_mask) {
		uint8_t value = 0;
		if(!read_reg(reg, value))
		{
			return false;
		}

		value &= ~clear_mask;
		value |= set_mask;

		if(!write_reg(reg, value))
		{
			return false;
		}

		return true;
	}

	// public members of mpu6500
	// Wakes the MPU-6500, verifies WHO_AM_I, and configures accelerometer and gyroscope ranges.
	bool mpu6500::init()
	{
	    constexpr uint8_t PWR_MGMT_1_SLEEP_BIT   = (1U << 6);
	    constexpr uint8_t PWR_MGMT_1_CLKSEL_AUTO = 0x01U;
	    constexpr uint8_t GYRO_FS_SEL_MASK       = (0x03U << 3);
	    constexpr uint8_t ACCEL_AFS_SEL_MASK     = (0x03U << 3);

	    // Exit sleep mode and select best available clock source (PLL)
	    if (!update_bits(REG::PWR_MGMT_1, PWR_MGMT_1_SLEEP_BIT, PWR_MGMT_1_CLKSEL_AUTO))
	    {
	        return false;
	    }

	    HAL_Delay(10);

	    // Confirm sensor identity (0x70 for MPU-6500)
	    if (!read_who_i_am())
	    {
	        return false;
	    }

	    if (enAcc)
	    {
	        const uint8_t accel_sel = static_cast<uint8_t>(accRange_) << 3;
	        if (!update_bits(REG::ACCEL_CONFIG, ACCEL_AFS_SEL_MASK, accel_sel))
	        {
	            return false;
	        }
	    }

	    if (enGryo)
	    {
	        const uint8_t gyro_sel = static_cast<uint8_t>(gyroRange_) << 3;
	        if (!update_bits(REG::GYRO_CONFIG, GYRO_FS_SEL_MASK, gyro_sel))
	        {
	            return false;
	        }
	    }

	    return true;
	}


	bool mpu6500::sample_imu(void) {
		uint8_t sample[NO_OF_AXIS * 2] = {0};

		if(!read_regs(REG::ACCEL_XOUT_H, sample, sizeof(sample)))
		{
			return false;
		}

		for(uint8_t Iter = 0; Iter < NO_OF_AXIS; ++Iter)
		{
			acc_raw[Iter] = (static_cast<uint16_t>(sample[2 * Iter]) << 8) | static_cast<uint16_t>(sample[2 * Iter + 1]);
		}

		if(!read_regs(REG::GYRO_XOUT_H, sample, sizeof(sample)))
		{
			return false;
		}

		for(uint8_t Iter = 0; Iter < NO_OF_AXIS; ++Iter)
		{
			gyro_raw[Iter] = (static_cast<uint16_t>(sample[2 * Iter]) << 8) | static_cast<uint16_t>(sample[2 * Iter + 1]);
		}
		return true;
	}


	void mpu6500::process_last_sample (std::array<float, NO_OF_AXIS> &acc, std::array<float, NO_OF_AXIS> &gyro)
	{
		const float accel_scale = 1.0f / ACCEL_LSB_PER_G[static_cast<size_t>(accRange_)];
		const float gyro_scale  = 1.0f / GYRO_LSB_PER_DPS[static_cast<size_t>(gyroRange_)];

		for (uint8_t iter = 0; iter < NO_OF_AXIS; ++iter)
		{
			acc_[iter] = static_cast<float>(acc_raw[iter]) * accel_scale;
			acc[iter]  = acc_[iter];

			gyro_[iter] = static_cast<float>(gyro_raw[iter]) * gyro_scale;
			gyro[iter]  = gyro_[iter];
		}
	}
}



