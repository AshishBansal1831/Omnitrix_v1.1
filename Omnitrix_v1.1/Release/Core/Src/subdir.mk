################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../Core/Src/Omnitrix.cpp \
../Core/Src/algo_task.cpp \
../Core/Src/cli_.cpp \
../Core/Src/cmd_handler.cpp \
../Core/Src/fifo.cpp \
../Core/Src/gc9a01a_spi.cpp \
../Core/Src/gui_task.cpp \
../Core/Src/imu_task.cpp \
../Core/Src/ipc_task.cpp \
../Core/Src/main.cpp \
../Core/Src/mpu6500.cpp \
../Core/Src/settings_task.cpp \
../Core/Src/uart_cli.cpp 

C_SRCS += \
../Core/Src/dma.c \
../Core/Src/gpio.c \
../Core/Src/i2c.c \
../Core/Src/spi.c \
../Core/Src/stm32f4xx_hal_msp.c \
../Core/Src/stm32f4xx_hal_timebase_tim.c \
../Core/Src/stm32f4xx_it.c \
../Core/Src/syscalls.c \
../Core/Src/sysmem.c \
../Core/Src/system_stm32f4xx.c \
../Core/Src/tim.c \
../Core/Src/usart.c 

C_DEPS += \
./Core/Src/dma.d \
./Core/Src/gpio.d \
./Core/Src/i2c.d \
./Core/Src/spi.d \
./Core/Src/stm32f4xx_hal_msp.d \
./Core/Src/stm32f4xx_hal_timebase_tim.d \
./Core/Src/stm32f4xx_it.d \
./Core/Src/syscalls.d \
./Core/Src/sysmem.d \
./Core/Src/system_stm32f4xx.d \
./Core/Src/tim.d \
./Core/Src/usart.d 

OBJS += \
./Core/Src/Omnitrix.o \
./Core/Src/algo_task.o \
./Core/Src/cli_.o \
./Core/Src/cmd_handler.o \
./Core/Src/dma.o \
./Core/Src/fifo.o \
./Core/Src/gc9a01a_spi.o \
./Core/Src/gpio.o \
./Core/Src/gui_task.o \
./Core/Src/i2c.o \
./Core/Src/imu_task.o \
./Core/Src/ipc_task.o \
./Core/Src/main.o \
./Core/Src/mpu6500.o \
./Core/Src/settings_task.o \
./Core/Src/spi.o \
./Core/Src/stm32f4xx_hal_msp.o \
./Core/Src/stm32f4xx_hal_timebase_tim.o \
./Core/Src/stm32f4xx_it.o \
./Core/Src/syscalls.o \
./Core/Src/sysmem.o \
./Core/Src/system_stm32f4xx.o \
./Core/Src/tim.o \
./Core/Src/uart_cli.o \
./Core/Src/usart.o 

CPP_DEPS += \
./Core/Src/Omnitrix.d \
./Core/Src/algo_task.d \
./Core/Src/cli_.d \
./Core/Src/cmd_handler.d \
./Core/Src/fifo.d \
./Core/Src/gc9a01a_spi.d \
./Core/Src/gui_task.d \
./Core/Src/imu_task.d \
./Core/Src/ipc_task.d \
./Core/Src/main.d \
./Core/Src/mpu6500.d \
./Core/Src/settings_task.d \
./Core/Src/uart_cli.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/Omnitrix.o: ../Core/Src/Omnitrix.cpp Core/Src/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m4 -std=gnu++14 -DUSE_HAL_DRIVER -DFREERTOS -DSTM32F407xx -c -I../Core/Inc -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/as_pkt" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/buffering" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/crc" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/fifo" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/InterfaceIO" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/InterfaceStream" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/lvgl-8.3.9" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/Aliens" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/FreeRTOS/portable/GCC/ARM_CM4F" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/FreeRTOS" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/FreeRTOS/include" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/SEGGER/Config" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/SEGGER/FreeRTOSV11" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/SEGGER/SEGGER" -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -Os -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"
Core/Src/%.o Core/Src/%.su Core/Src/%.cyclo: ../Core/Src/%.cpp Core/Src/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m4 -std=gnu++14 -DUSE_HAL_DRIVER -DFREERTOS -DSTM32F407xx -c -I../Core/Inc -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/as_pkt" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/buffering" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/crc" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/fifo" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/InterfaceIO" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/common_libr/InterfaceStream" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/lvgl-8.3.9" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Core/Aliens" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/FreeRTOS/portable/GCC/ARM_CM4F" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/FreeRTOS" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/FreeRTOS/include" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/SEGGER/Config" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/SEGGER/FreeRTOSV11" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/SEGGER/SEGGER" -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -Os -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"
Core/Src/%.o Core/Src/%.su Core/Src/%.cyclo: ../Core/Src/%.c Core/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -DUSE_HAL_DRIVER -DFREERTOS -DSTM32F407xx -c -I../Core/Inc -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/SEGGER/Config" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/SEGGER/FreeRTOSV11" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/FreeRTOS/include" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/SEGGER/SEGGER" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/FreeRTOS" -I"/home/ashish/Personal_Projects/OmniWatchv1.1/Omnitrix_v1.1/Middlewares/FreeRTOS/portable/GCC/ARM_CM4F" -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -Oz -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src

clean-Core-2f-Src:
	-$(RM) ./Core/Src/Omnitrix.cyclo ./Core/Src/Omnitrix.d ./Core/Src/Omnitrix.o ./Core/Src/Omnitrix.su ./Core/Src/algo_task.cyclo ./Core/Src/algo_task.d ./Core/Src/algo_task.o ./Core/Src/algo_task.su ./Core/Src/cli_.cyclo ./Core/Src/cli_.d ./Core/Src/cli_.o ./Core/Src/cli_.su ./Core/Src/cmd_handler.cyclo ./Core/Src/cmd_handler.d ./Core/Src/cmd_handler.o ./Core/Src/cmd_handler.su ./Core/Src/dma.cyclo ./Core/Src/dma.d ./Core/Src/dma.o ./Core/Src/dma.su ./Core/Src/fifo.cyclo ./Core/Src/fifo.d ./Core/Src/fifo.o ./Core/Src/fifo.su ./Core/Src/gc9a01a_spi.cyclo ./Core/Src/gc9a01a_spi.d ./Core/Src/gc9a01a_spi.o ./Core/Src/gc9a01a_spi.su ./Core/Src/gpio.cyclo ./Core/Src/gpio.d ./Core/Src/gpio.o ./Core/Src/gpio.su ./Core/Src/gui_task.cyclo ./Core/Src/gui_task.d ./Core/Src/gui_task.o ./Core/Src/gui_task.su ./Core/Src/i2c.cyclo ./Core/Src/i2c.d ./Core/Src/i2c.o ./Core/Src/i2c.su ./Core/Src/imu_task.cyclo ./Core/Src/imu_task.d ./Core/Src/imu_task.o ./Core/Src/imu_task.su ./Core/Src/ipc_task.cyclo ./Core/Src/ipc_task.d ./Core/Src/ipc_task.o ./Core/Src/ipc_task.su ./Core/Src/main.cyclo ./Core/Src/main.d ./Core/Src/main.o ./Core/Src/main.su ./Core/Src/mpu6500.cyclo ./Core/Src/mpu6500.d ./Core/Src/mpu6500.o ./Core/Src/mpu6500.su ./Core/Src/settings_task.cyclo ./Core/Src/settings_task.d ./Core/Src/settings_task.o ./Core/Src/settings_task.su ./Core/Src/spi.cyclo ./Core/Src/spi.d ./Core/Src/spi.o ./Core/Src/spi.su ./Core/Src/stm32f4xx_hal_msp.cyclo ./Core/Src/stm32f4xx_hal_msp.d ./Core/Src/stm32f4xx_hal_msp.o ./Core/Src/stm32f4xx_hal_msp.su ./Core/Src/stm32f4xx_hal_timebase_tim.cyclo ./Core/Src/stm32f4xx_hal_timebase_tim.d ./Core/Src/stm32f4xx_hal_timebase_tim.o ./Core/Src/stm32f4xx_hal_timebase_tim.su ./Core/Src/stm32f4xx_it.cyclo ./Core/Src/stm32f4xx_it.d ./Core/Src/stm32f4xx_it.o ./Core/Src/stm32f4xx_it.su ./Core/Src/syscalls.cyclo ./Core/Src/syscalls.d ./Core/Src/syscalls.o ./Core/Src/syscalls.su ./Core/Src/sysmem.cyclo ./Core/Src/sysmem.d ./Core/Src/sysmem.o ./Core/Src/sysmem.su ./Core/Src/system_stm32f4xx.cyclo ./Core/Src/system_stm32f4xx.d ./Core/Src/system_stm32f4xx.o ./Core/Src/system_stm32f4xx.su ./Core/Src/tim.cyclo ./Core/Src/tim.d ./Core/Src/tim.o ./Core/Src/tim.su ./Core/Src/uart_cli.cyclo ./Core/Src/uart_cli.d ./Core/Src/uart_cli.o ./Core/Src/uart_cli.su ./Core/Src/usart.cyclo ./Core/Src/usart.d ./Core/Src/usart.o ./Core/Src/usart.su

.PHONY: clean-Core-2f-Src

