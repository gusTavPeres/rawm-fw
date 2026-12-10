# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(m54_mouse)

# core compartilhado do rawm-fw (sensor, config, protocolo, energia, rgb, macros...)
set(CORE ${CMAKE_CURRENT_SOURCE_DIR}/../../../common)
file(GLOB CORE_SRC CONFIGURE_DEPENDS ${CORE}/src/*.c)

target_include_directories(app PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/../common/include src ${CORE}/include)
# main + shim (API m54_sensor_* -> rawm_sensor_*) + todo o core compartilhado
target_sources(app PRIVATE src/main.c src/sensor_shim.c ${CORE_SRC})
