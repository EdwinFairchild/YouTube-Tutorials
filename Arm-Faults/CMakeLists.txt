cmake_minimum_required(VERSION 3.22)
project(bkpt_debug_fault C)

set(_cpu cortex-m4)
set(_linker ${CMAKE_CURRENT_SOURCE_DIR}/fault.ld)
add_executable(faultfw main.c startup.c)
set_target_properties(faultfw PROPERTIES OUTPUT_NAME "faultfw-g474" SUFFIX ".elf" LINK_DEPENDS "${_linker}")
target_compile_options(faultfw PRIVATE -mcpu=${_cpu} -mthumb -mfloat-abi=softfp -mfpu=fpv4-sp-d16 -Og -fno-inline -fno-optimize-sibling-calls -g3 -falign-functions=4 -ffreestanding -Wall -Wextra)
target_link_options(faultfw PRIVATE -mcpu=${_cpu} -mthumb -mfloat-abi=softfp -mfpu=fpv4-sp-d16 -nostartfiles -T${_linker} -Wl,--gc-sections)
