if(CONFIG_MF_LSM6DSV16X)
  set(MF_LSM6DSV16X_PID external/lsm6dsv16x-pid)

  zephyr_include_directories(include ${MF_LSM6DSV16X_PID})

  zephyr_library()
  zephyr_library_sources(
    mf_lsm6dsv16x.c
    ${MF_LSM6DSV16X_PID}/lsm6dsv16x_reg.c
  )
endif()
