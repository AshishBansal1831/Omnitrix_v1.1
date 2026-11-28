/*
 * mpu6500.hpp
 *
 *  Created on: 26-Nov-2026
 *      Author: ashish
 */

#ifndef INC_MPU6500_HPP_
#define INC_MPU6500_HPP_

#include <stdint.h>
#include <array>
#include "i2c.h"

namespace imu {

	enum class ACC_RANGE {
		RANGE_2G,
		RANGE_4G,
		RANGE_8G,
		RANGE_16G,
	};

	enum class GYRO_RANGE {
		RANGE_250DPS,
		RANGE_500DPS,
		RANGE_1000DPS,
		RANGE_2000DPS,
	};

	constexpr uint8_t NO_OF_AXIS = 3;

	class mpu6500 {
		constexpr static uint8_t MPU6500_I2C_ADDR  = (0x68 << 1); // Note: STM32 HAL expects the 7-bit address shifted left by 1
		constexpr static uint8_t WHO_AM_I_VAL = 0x70;

		// In mpu6500.hpp (example for g and deg/s; use 1000.0f / ... if you want mg)
		const float ACCEL_LSB_PER_G[4]   = {16384.0f, 8192.0f, 4096.0f, 2048.0f};
		const float GYRO_LSB_PER_DPS[4] = {131.0f,   65.5f,   32.8f,   16.4f};

		I2C_HandleTypeDef &handle_;
		uint8_t readDone_;
		ACC_RANGE accRange_;
		GYRO_RANGE gyroRange_;
		uint8_t samplingRate_;

		bool enAcc = false;
		bool enGryo = false;

		std::array<int16_t, NO_OF_AXIS> acc_raw;
		std::array<int16_t, NO_OF_AXIS> gyro_raw;

		std::array<float, NO_OF_AXIS> acc_;
		std::array<float, NO_OF_AXIS> gyro_;


		enum class REG : uint8_t {
		    SELF_TEST_X_GYRO  = 0x00,
		    SELF_TEST_Y_GYRO  = 0x01,
		    SELF_TEST_Z_GYRO  = 0x02,
		    SELF_TEST_X_ACCEL = 0x0D,
		    SELF_TEST_Y_ACCEL = 0x0E,
		    SELF_TEST_Z_ACCEL = 0x0F,
		    XG_OFFSET_H       = 0x13,
		    XG_OFFSET_L       = 0x14,
		    YG_OFFSET_H       = 0x15,
		    YG_OFFSET_L       = 0x16,
		    ZG_OFFSET_H       = 0x17,
		    ZG_OFFSET_L       = 0x18,
		    SMPLRT_DIV        = 0x19,
		    CONFIG            = 0x1A,
		    GYRO_CONFIG       = 0x1B,
		    ACCEL_CONFIG      = 0x1C,
		    ACCEL_CONFIG_2    = 0x1D,
		    LP_ACCEL_ODR      = 0x1E,
		    WOM_THR           = 0x1F,
		    FIFO_EN           = 0x23,
		    I2C_MST_CTRL      = 0x24,
		    INT_PIN_CFG       = 0x37,
		    INT_ENABLE        = 0x38,
		    INT_STATUS        = 0x3A,
		    ACCEL_XOUT_H      = 0x3B,
		    ACCEL_XOUT_L      = 0x3C,
		    ACCEL_YOUT_H      = 0x3D,
		    ACCEL_YOUT_L      = 0x3E,
		    ACCEL_ZOUT_H      = 0x3F,
		    ACCEL_ZOUT_L      = 0x40,
		    TEMP_OUT_H        = 0x41,
		    TEMP_OUT_L        = 0x42,
		    GYRO_XOUT_H       = 0x43,
		    GYRO_XOUT_L       = 0x44,
		    GYRO_YOUT_H       = 0x45,
		    GYRO_YOUT_L       = 0x46,
		    GYRO_ZOUT_H       = 0x47,
		    GYRO_ZOUT_L       = 0x48,
		    SIGNAL_PATH_RESET = 0x68,
		    ACCEL_INTEL_CTRL  = 0x69,
		    USER_CTRL         = 0x6A,
		    PWR_MGMT_1        = 0x6B,
		    PWR_MGMT_2        = 0x6C,
		    FIFO_COUNTH       = 0x72,
		    FIFO_COUNTL       = 0x73,
		    FIFO_R_W          = 0x74,
		    WHO_AM_I          = 0x75,
		    XA_OFFSET_H       = 0x77,
		    XA_OFFSET_L       = 0x78,
		    YA_OFFSET_H       = 0x7A,
		    YA_OFFSET_L       = 0x7B,
		    ZA_OFFSET_H       = 0x7D,
		    ZA_OFFSET_L       = 0x7E
		};


		bool write_reg(REG reg, uint8_t value) noexcept;
		bool read_reg(REG reg, uint8_t &value) noexcept;
		bool read_regs(REG start_reg, uint8_t *buf, size_t len) noexcept;
		bool update_bits(REG reg, uint8_t clear_mask, uint8_t set_mask) noexcept;


		// returns if read is successful
		bool read_who_i_am()
		{
			uint8_t who_am_i_val = 0;

			if(!read_reg(REG::WHO_AM_I, who_am_i_val))
			{
				return false;
			}

			if(WHO_AM_I_VAL != who_am_i_val)
			{
				return false;
			}

			return true;
		}

	public :

		mpu6500(I2C_HandleTypeDef &ref) : handle_(ref) {}
		mpu6500(I2C_HandleTypeDef &ref, ACC_RANGE accRange) : handle_(ref), accRange_(accRange), enAcc(true) {}
		mpu6500(I2C_HandleTypeDef &ref, GYRO_RANGE gyroRange) : handle_(ref), gyroRange_(gyroRange), enGryo(true) {}
		mpu6500(I2C_HandleTypeDef &ref, ACC_RANGE accRange, GYRO_RANGE gyroRange) : handle_(ref), accRange_(accRange), gyroRange_(gyroRange), enAcc(true), enGryo(true) {}

		bool init();

		bool sample_imu(void);
		bool set_odr_1khz_base(uint8_t smplrt_div);
		void process_last_sample (std::array<float, NO_OF_AXIS> &acc, std::array<float, NO_OF_AXIS> &gyro);
	};

}


#endif /* INC_MPU6500_HPP_ */
