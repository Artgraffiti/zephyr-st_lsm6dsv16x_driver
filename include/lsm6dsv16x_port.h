#ifndef LSM6DSV16X_PORT_H
#define LSM6DSV16X_PORT_H

#include <zephyr/device.h>
#include <lsm6dsv16x_reg.h>

#ifdef __cplusplus
extern "C" {
#endif

const stmdev_ctx_t *lsm6dsv16x_port_ctx_get(const struct device *dev);
int lsm6dsv16x_port_drdy_enable(const struct device *dev);

#ifdef __cplusplus
}
#endif

#endif
