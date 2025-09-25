################################################################################
# MRS Version: 2.2.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Debug/debug.c 

C_DEPS += \
./Debug/debug.d 

OBJS += \
./Debug/debug.o 


EXPANDS += \
./Debug/debug.c.234r.expand 



# Each subdirectory must supply rules for building sources it contributes
Debug/%.o: ../Debug/%.c
	@	riscv-none-embed-gcc -march=rv32ecxw -mabi=ilp32e -msmall-data-limit=0 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -I"c:/Users/30382/Desktop/ch32v003电控/CH32V003F4P6-KVMController - 6.29后加语音和AI模块api，改动记忆部分/Debug" -I"c:/Users/30382/Desktop/ch32v003电控/CH32V003F4P6-KVMController - 6.29后加语音和AI模块api，改动记忆部分/Core" -I"c:/Users/30382/Desktop/ch32v003电控/CH32V003F4P6-KVMController - 6.29后加语音和AI模块api，改动记忆部分/User" -I"c:/Users/30382/Desktop/ch32v003电控/CH32V003F4P6-KVMController - 6.29后加语音和AI模块api，改动记忆部分/Peripheral/inc" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

