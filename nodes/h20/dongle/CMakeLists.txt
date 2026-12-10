# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(m54_dongle)

target_include_directories(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../common/include ${CMAKE_CURRENT_SOURCE_DIR}/../common/src)
target_sources(app PRIVATE src/main.c ../common/src/usb_dev.c ../common/src/hid_desc.c)
