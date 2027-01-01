cmake_minimum_required(VERSION 3.22)
project(bkpt_debug_fault C)

set(FAULT_TARGET g474 CACHE STRING "Chip to build for: the name of a file in targets/")
# fault.ld uses 32K of flash at 0x08000000 and 12K of RAM at 0x20000000.
# A target with a different memory map can set its own FAULT_LINKER.
set(FAULT_LINKER ${CMAKE_CURRENT_SOURCE_DIR}/fault.ld)
include(${CMAKE_CURRENT_SOURCE_DIR}/targets/${FAULT_TARGET}.cmake)

add_executable(faultfw main.c startup.c ${FAULT_BOARD})
set_target_properties(faultfw PROPERTIES OUTPUT_NAME "faultfw-${FAULT_TARGET}" SUFFIX ".elf" LINK_DEPENDS "${FAULT_LINKER}")
target_include_directories(faultfw PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(faultfw PRIVATE ${FAULT_CPU_FLAGS} -Og -fno-inline -fno-optimize-sibling-calls -g3 -falign-functions=4 -ffreestanding -Wall -Wextra)
target_link_options(faultfw PRIVATE ${FAULT_CPU_FLAGS} -nostartfiles -T${FAULT_LINKER} -Wl,--gc-sections)
