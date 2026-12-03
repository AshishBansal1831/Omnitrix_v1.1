/*
 * mpu6500.cpp
 *
 *  Created on: 26-Nov-2026
 *      Author: ashish
 */

#include "mpu6500.hpp"
#include "FreeRTOS.h"
#include "task.h"

namespace imu {

	// private members of mpu6500
	bool mpu6500::write_reg(REG reg, uint8_t value)
	{
		if(HAL_I2C_Mem_Write(&handle_, static_cast<uint16_t>(MPU6500_I2C_ADDR), static_cast<uint16_t>(reg), I2C_MEMADD_SIZE_8BIT, &value, 1, 20) != HAL_OK)
		{
			return false;
		}
		return true;
	}

	bool mpu6500::read_reg(REG reg, uint8_t &value)
	{
		if(HAL_I2C_Mem_Read(&handle_, static_cast<uint16_t>(MPU6500_I2C_ADDR), static_cast<uint16_t>(reg), I2C_MEMADD_SIZE_8BIT, &value, 1, HAL_MAX_DELAY) != HAL_OK)
		{
//			volatile HAL_I2C_StateTypeDef status = HAL_I2C_GetState(&hi2c1);
			return false;
		}
		return true;
	}

	bool mpu6500::read_regs(REG start_reg, uint8_t *buf, size_t len) {
		if(HAL_I2C_Mem_Read(&handle_, static_cast<uint16_t>(MPU6500_I2C_ADDR), static_cast<uint16_t>(start_reg), I2C_MEMADD_SIZE_8BIT, buf, len, 20) != HAL_OK)
		{
			return false;
		}
		return true;
	}

	bool mpu6500::update_bits(REG reg, uint8_t clear_mask, uint8_t set_mask) {
		uint8_t value = 0;
		if(!read_reg(reg, value))
		{
			return false; // returning from here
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
	    constexpr uint8_t PWR_MGMT_1_H_RESET	 = (0x07);
	    constexpr uint8_t GYRO_FS_SEL_MASK       = (0x03U << 3);
	    constexpr uint8_t ACCEL_AFS_SEL_MASK     = (0x03U << 3);

		constexpr uint8_t RAW_DATA_RDY_EN_BIT  = (1U << 0);
		constexpr uint8_t LATCH_INT_EN_BIT     = (1U << 5);
		constexpr uint8_t INT_ANYRD_2CLEAR_BIT = (1U << 4);

	    // Exit sleep mode and select best available clock source (PLL)
	    if (!update_bits(REG::PWR_MGMT_1, PWR_MGMT_1_SLEEP_BIT | PWR_MGMT_1_H_RESET, PWR_MGMT_1_CLKSEL_AUTO))
	    {
//	        return false;
	    }
#ifndef FREERTOS
	    HAL_Delay(10);
#else
	    vTaskDelay(pdMS_TO_TICKS(10));
#endif
	    // Confirm sensor identity (0x70 for MPU-6500)
	    if (!read_who_i_am())
	    {
	        return false;
	    }

	    // Clear INT_PIN_CFG latch/clear bits first, then apply desired mode
		uint8_t pin_cfg_clear = LATCH_INT_EN_BIT | INT_ANYRD_2CLEAR_BIT;
		uint8_t pin_cfg_set   = INT_ANYRD_2CLEAR_BIT /*| (latch_until_cleared ? LATCH_INT_EN_BIT : 0U)*/;

		if (!update_bits(REG::INT_PIN_CFG, pin_cfg_clear, pin_cfg_set))
		{
			return false;
		}

		if(!update_bits(REG::INT_ENABLE, RAW_DATA_RDY_EN_BIT, RAW_DATA_RDY_EN_BIT))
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

	    set_odr_1khz_base(9);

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

	// Sets ODR = Gyro_ODR / (1 + smplrt_div).
	// For 100 Hz from a 1 kHz gyro rate: 1000 / (1 + 9) = 100 Hz.
	bool mpu6500::set_odr_1khz_base(uint8_t smplrt_div)
	{
	    constexpr uint8_t SMPLRT_DIV_REG  = 0x19U;
	    constexpr uint8_t CONFIG_REG      = 0x1AU;
	    constexpr uint8_t GYRO_CONFIG_REG = 0x1BU;
	    constexpr uint8_t ACCEL_CFG2_REG  = 0x1DU;

	    // 1. Enable gyro DLPF (FCHOICE_B = 00 -> bits [1:0] = 00 in GYRO_CONFIG)
	    if (!update_bits(static_cast<REG>(GYRO_CONFIG_REG), 0x03U, 0x00U))
	    {
	        return false;
	    }

	    // 2. Set gyro DLPF_CFG = 3 (e.g., ~41 Hz BW) in CONFIG bits [2:0] -> 1 kHz base rate
	    if (!update_bits(static_cast<REG>(CONFIG_REG), 0x07U, 0x03U))
	    {
	        return false;
	    }

	    // 3. Set accel DLPF active (ACCEL_FCHOICE_B = 0 -> bit 3 = 0) and A_DLPF_CFG = 3 in ACCEL_CONFIG2
	    if (!update_bits(static_cast<REG>(ACCEL_CFG2_REG), 0x0FU, 0x03U))
	    {
	        return false;
	    }

	    // 4. Write divider: ODR = 1000 Hz / (1 + smplrt_div)
	    return write_reg(static_cast<REG>(SMPLRT_DIV_REG), smplrt_div);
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



