# SPDX-License-Identifier: Apache-2.0
# Segunda imagem: nucleo de radio (cpurad) como PTX.
ExternalZephyrProject_Add(
  APPLICATION radio
  SOURCE_DIR  ${APP_DIR}/../radio
  BOARD       nrf54h20dk/nrf54h20/cpurad
  BOARD_REVISION ${BOARD_REVISION}
)
set_config_bool(radio CONFIG_M54_ROLE_PTX y)
sysbuild_add_dependencies(CONFIGURE ${DEFAULT_IMAGE} radio)
sysbuild_add_dependencies(FLASH ${DEFAULT_IMAGE} radio)
