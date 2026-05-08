################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/BSP/B-L475E-IOT01/stm32l475e_iot01_qspi.c 

OBJS += \
./Drivers/BSP/B-L475E-IOT01/stm32l475e_iot01_qspi.o 

C_DEPS += \
./Drivers/BSP/B-L475E-IOT01/stm32l475e_iot01_qspi.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers/BSP/B-L475E-IOT01/%.o Drivers/BSP/B-L475E-IOT01/%.su Drivers/BSP/B-L475E-IOT01/%.cyclo: ../Drivers/BSP/B-L475E-IOT01/%.c Drivers/BSP/B-L475E-IOT01/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32L475xx -DHAVE_NETWORK_INFO -c -I../Core/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32L4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/ST/AI/Inc -I../Middlewares/ST/AI/Misc/Inc -I../Middlewares/ST/AI/Validation/Inc -I../Middlewares/ST/AI/Misc/Src -I../Middlewares/ST/AI/Validation/Src -I../Drivers/BSP/B-L475E-IOT01 -I../Drivers/BSP/Components/mx25r6435f -I../Drivers/STM32L4xx_HAL_Driver/Src -I../AI/App -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers-2f-BSP-2f-B-2d-L475E-2d-IOT01

clean-Drivers-2f-BSP-2f-B-2d-L475E-2d-IOT01:
	-$(RM) ./Drivers/BSP/B-L475E-IOT01/stm32l475e_iot01_qspi.cyclo ./Drivers/BSP/B-L475E-IOT01/stm32l475e_iot01_qspi.d ./Drivers/BSP/B-L475E-IOT01/stm32l475e_iot01_qspi.o ./Drivers/BSP/B-L475E-IOT01/stm32l475e_iot01_qspi.su

.PHONY: clean-Drivers-2f-BSP-2f-B-2d-L475E-2d-IOT01

