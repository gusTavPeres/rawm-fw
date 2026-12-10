# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(m54_mouse)

# core compartilhado do rawm-fw (driver PAW3950 confirmado por RE, etc.)
set(CORE ${CMAKE_CURRENT_SOURCE_DIR}/../../../common)

target_include_directories(app PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/../common/include src ${CORE}/include)
target_sources(app PRIVATE src/main.c)
target_sources_ifdef(CONFIG_M54_SENSOR_FAKE app PRIVATE src/sensor_fake.c)
# PAW3950: driver COMPARTILHADO (common/) + shim p/ a API m54_sensor_*
target_sources_ifdef(CONFIG_M54_SENSOR_PAW3950 app PRIVATE
	src/sensor_shim.c ${CORE}/src/paw3950.c)
