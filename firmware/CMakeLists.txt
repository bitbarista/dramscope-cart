# DRAMscope cartridge firmware -- Raspberry Pi Pico 2 (RP2350).
#   bash firmware/build.sh      (sets the toolchain and SDK paths)
cmake_minimum_required(VERSION 3.13)
set(PICO_BOARD pico2)
set(PICO_PLATFORM rp2350-arm-s)
include(pico_sdk_import.cmake)
project(dramscope_cart C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

# The image comes from the PUBLIC DRAMscope release pinned in dramscope.pin
# (MIT), exported, patched and proven by build.sh: ROML + ROMH.
# ⚠ No default: an unset path used to mean ~/Projects/dramscope/build, the
# public repo's scratch output, which is whatever was last built there.
if(NOT DRAMSCOPE_BUILD)
    message(FATAL_ERROR "build with firmware/build.sh -- it sets DRAMSCOPE_BUILD from dramscope.pin")
endif()
set(ROML "${DRAMSCOPE_BUILD}/dramscope_roml.bin")
set(ROMH "${DRAMSCOPE_BUILD}/dramscope_romh.bin")
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/rom_image.h
    COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/bin2c.py ${ROML} ${ROMH}
            ${CMAKE_CURRENT_BINARY_DIR}/rom_image.h
    DEPENDS ${ROML} ${ROMH} ${CMAKE_CURRENT_SOURCE_DIR}/tools/bin2c.py)

# Page 1 (the start screen) and where the Pico must serve things: from the patched build's
# own labels (firmware/patches/01-results-log.patch builds dramscope_pg1.bin).
set(PG1 "${DRAMSCOPE_BUILD}/dramscope_pg1.bin")
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/cart_layout.h
    COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/layout2h.py
            ${DRAMSCOPE_BUILD}/dramscope.labels ${DRAMSCOPE_BUILD}/dramscope_pg1.labels ${PG1}
            ${DRAMSCOPE_BUILD}/dramscope_pg3.bin ${DRAMSCOPE_BUILD}/dramscope_pg4.bin
            ${CMAKE_CURRENT_BINARY_DIR}/cart_layout.h
    DEPENDS ${PG1} ${DRAMSCOPE_BUILD}/dramscope_pg3.bin ${DRAMSCOPE_BUILD}/dramscope_pg4.bin
            ${DRAMSCOPE_BUILD}/dramscope.labels ${CMAKE_CURRENT_SOURCE_DIR}/tools/layout2h.py)

add_executable(dramscope_cart src/main.c src/cart_core.c src/log_core.c src/start.c
               third_party/qrcodegen/qrcodegen.c
               ${CMAKE_CURRENT_BINARY_DIR}/rom_image.h ${CMAKE_CURRENT_BINARY_DIR}/cart_layout.h)
target_include_directories(dramscope_cart PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/qrcodegen)
pico_generate_pio_header(dramscope_cart ${CMAKE_CURRENT_SOURCE_DIR}/src/cart.pio)
target_include_directories(dramscope_cart PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
# what `picotool info -a` reports: the release, the patches, the image
pico_set_program_description(dramscope_cart "${DRAMSCOPE_DESC}")
option(PSU_DIAG "diagnostic: raw ADC counts on the start screen (2026-10-18)" OFF)
if(PSU_DIAG)
  target_compile_definitions(dramscope_cart PRIVATE PSU_DIAG=1)
endif()
target_link_libraries(dramscope_cart pico_stdlib pico_bootrom hardware_pio hardware_dma
                      hardware_flash hardware_adc)
pico_enable_stdio_usb(dramscope_cart 0)
pico_enable_stdio_uart(dramscope_cart 0)
# Rev B board (default) or Rev A: -DCART_REV=A for the bench Rev A boards.
set(CART_REV "B" CACHE STRING "cartridge PCB revision: A or B")
if(CART_REV STREQUAL "A")
  target_compile_definitions(dramscope_cart PRIVATE CART_REV_B=0)
else()
  target_compile_definitions(dramscope_cart PRIVATE CART_REV_B=1)
endif()
pico_add_extra_outputs(dramscope_cart)
