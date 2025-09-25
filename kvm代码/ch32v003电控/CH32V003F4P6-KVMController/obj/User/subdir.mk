################################################################################
# MRS Version: 2.2.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../User/Detect.c \
../User/InnerFlash.c \
../User/OLED.c \
../User/OLED_Data.c \
../User/SwitchLogic.c \
../User/USART.c \
../User/ch32v00x_it.c \
../User/main.c \
../User/system_ch32v00x.c 

C_DEPS += \
./User/Detect.d \
./User/InnerFlash.d \
./User/OLED.d \
./User/OLED_Data.d \
./User/SwitchLogic.d \
./User/USART.d \
./User/ch32v00x_it.d \
./User/main.d \
./User/system_ch32v00x.d 

OBJS += \
./User/Detect.o \
./User/InnerFlash.o \
./User/OLED.o \
./User/OLED_Data.o \
./User/SwitchLogic.o \
./User/USART.o \
./User/ch32v00x_it.o \
./User/main.o \
./User/system_ch32v00x.o 


EXPANDS += \
./User/Detect.c.234r.expand \
./User/InnerFlash.c.234r.expand \
./User/OLED.c.234r.expand \
./User/OLED_Data.c.234r.expand \
./User/SwitchLogic.c.234r.expand \
./User/USART.c.234r.expand \
./User/ch32v00x_it.c.234r.expand \
./User/main.c.234r.expand \
./User/system_ch32v00x.c.234r.expand 



# Each subdirectory must supply rules for building sources it contributes
User/%.o: ../User/%.c
	@	riscv-none-embed-gcc -march=rv32ecxw -mabi=ilp32e -msmall-data-limit=0 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -I"c:/Users/30382/Desktop/ch32v003电控/CH32V003F4P6-KVMController - 6.29后加语音和AI模块api，改动记忆部分/Debug" -I"c:/Users/30382/Desktop/ch32v003电控/CH32V003F4P6-KVMController - 6.29后加语音和AI模块api，改动记忆部分/Core" -I"c:/Users/30382/Desktop/ch32v003电控/CH32V003F4P6-KVMController - 6.29后加语音和AI模块api，改动记忆部分/User" -I"c:/Users/30382/Desktop/ch32v003电控/CH32V003F4P6-KVMController - 6.29后加语音和AI模块api，改动记忆部分/Peripheral/inc" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

