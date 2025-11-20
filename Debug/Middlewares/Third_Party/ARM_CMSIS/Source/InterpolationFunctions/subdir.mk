################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctions.c \
../Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctionsF16.c 

OBJS += \
./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctions.o \
./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctionsF16.o 

C_DEPS += \
./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctions.d \
./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctionsF16.d 


# Each subdirectory must supply rules for building sources it contributes
Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/%.o Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/%.su Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/%.cyclo: ../Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/%.c Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G474xx -c -I../Core/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32G4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/ARM_CMSIS/CMSIS/Core/Include/ -I../Middlewares/Third_Party/ARM_CMSIS/PrivateInclude/ -I../Middlewares/Third_Party/ARM_CMSIS/Include/ -I../Middlewares/Third_Party/ARM_CMSIS/Include -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/BasicMathFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/BayesFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/CommonTables" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/ComplexMathFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/ControllerFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/DistanceFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/FastMathFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/FilteringFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/InterpolationFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/MatrixFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/QuaternionMathFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/StatisticsFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/SupportFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/SVMFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/TransformFunctions" -I"C:/Users/ioonz/STM32CubeIDE/workspace_1.17.0/QEI/Source/WindowFunctions" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Middlewares-2f-Third_Party-2f-ARM_CMSIS-2f-Source-2f-InterpolationFunctions

clean-Middlewares-2f-Third_Party-2f-ARM_CMSIS-2f-Source-2f-InterpolationFunctions:
	-$(RM) ./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctions.cyclo ./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctions.d ./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctions.o ./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctions.su ./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctionsF16.cyclo ./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctionsF16.d ./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctionsF16.o ./Middlewares/Third_Party/ARM_CMSIS/Source/InterpolationFunctions/InterpolationFunctionsF16.su

.PHONY: clean-Middlewares-2f-Third_Party-2f-ARM_CMSIS-2f-Source-2f-InterpolationFunctions

