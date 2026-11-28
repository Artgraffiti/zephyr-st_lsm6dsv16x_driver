#ifndef MF_LSM6DSV16X_H
#define MF_LSM6DSV16X_H

#include <zephyr/device.h>
#include <lsm6dsv16x_reg.h>

const stmdev_ctx_t *mf_lsm6dsv16x_ctx_get(const struct device *dev);
int mf_lsm6dsv16x_drdy_enable(const struct device *dev);

#endif
