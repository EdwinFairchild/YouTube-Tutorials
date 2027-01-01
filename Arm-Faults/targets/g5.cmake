# STM32G5, Cortex-M33 with TrustZone disabled (TZEN = 0)
set(FAULT_CPU_FLAGS -mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -mfpu=fpv5-sp-d16)
set(FAULT_BOARD targets/board_g5.c)
