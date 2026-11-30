if(CONFIG_LSM6DSV16X_PORT)
  set(LSM6DSV16X_PORT_PID external/lsm6dsv16x-pid)

  zephyr_include_directories(include ${LSM6DSV16X_PORT_PID})

  zephyr_library()
  zephyr_library_sources(
    lsm6dsv16x_port.c
    ${LSM6DSV16X_PORT_PID}/lsm6dsv16x_reg.c
  )
endif()
