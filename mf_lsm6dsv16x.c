#define DT_DRV_COMPAT st_lsm6dsv16x_port

#include "mf_lsm6dsv16x.h"

#include <errno.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/kernel.h>

#define MF_LSM6DSV16X_SPI_READ BIT(7)
#define MF_LSM6DSV16X_INIT_PRIORITY 90

struct mf_lsm6dsv16x_config {
	struct spi_dt_spec spi;
	lsm6dsv16x_xl_full_scale_t accel_range;
	lsm6dsv16x_gy_full_scale_t gyro_range;
	lsm6dsv16x_data_rate_t accel_odr;
	lsm6dsv16x_data_rate_t gyro_odr;
	uint8_t drdy_pin;
	bool drdy_pulsed;
};

static int32_t mf_lsm6dsv16x_spi_read(void *handle, uint8_t reg, uint8_t *buf, uint16_t len)
{
	const struct spi_dt_spec *spi = handle;
	uint8_t command = reg | MF_LSM6DSV16X_SPI_READ;
	const struct spi_buf tx_buf = { .buf = &command, .len = 1 };
	const struct spi_buf rx_buf[] = { { .len = 1 }, { .buf = buf, .len = len } };
	const struct spi_buf_set tx = { .buffers = &tx_buf, .count = 1 };
	const struct spi_buf_set rx = { .buffers = rx_buf, .count = ARRAY_SIZE(rx_buf) };

	return spi_transceive_dt(spi, &tx, &rx);
}

static int32_t mf_lsm6dsv16x_spi_write(void *handle, uint8_t reg, const uint8_t *buf, uint16_t len)
{
	const struct spi_dt_spec *spi = handle;
	const struct spi_buf buffers[] = { { .buf = &reg, .len = 1 },
					     { .buf = (void *)buf, .len = len } };
	const struct spi_buf_set tx = { .buffers = buffers, .count = ARRAY_SIZE(buffers) };

	return spi_write_dt(spi, &tx);
}

static void mf_lsm6dsv16x_delay(uint32_t ms)
{
	k_msleep(ms);
}

const stmdev_ctx_t *mf_lsm6dsv16x_ctx_get(const struct device *dev)
{
	return dev->data;
}

int mf_lsm6dsv16x_drdy_enable(const struct device *dev)
{
	const struct mf_lsm6dsv16x_config *config = dev->config;
	const stmdev_ctx_t *ctx = mf_lsm6dsv16x_ctx_get(dev);
	const bool accel = config->accel_odr != LSM6DSV16X_ODR_OFF;
	lsm6dsv16x_pin_int_route_t route;
	int ret;

	if (!device_is_ready(dev)) {
		return -ENODEV;
	}
	if (!accel && config->gyro_odr == LSM6DSV16X_ODR_OFF) {
		return -EINVAL;
	}

	ret = lsm6dsv16x_data_ready_mode_set(ctx, config->drdy_pulsed ?
					    LSM6DSV16X_DRDY_PULSED : LSM6DSV16X_DRDY_LATCHED);
	if (ret != 0) {
		return ret;
	}

	ret = config->drdy_pin == 1 ? lsm6dsv16x_pin_int1_route_get(ctx, &route) :
				     lsm6dsv16x_pin_int2_route_get(ctx, &route);
	if (ret != 0) {
		return ret;
	}

	route.drdy_xl = accel;
	route.drdy_g = !accel;
	return config->drdy_pin == 1 ? lsm6dsv16x_pin_int1_route_set(ctx, &route) :
				      lsm6dsv16x_pin_int2_route_set(ctx, &route);
}

static int mf_lsm6dsv16x_init(const struct device *dev)
{
	const struct mf_lsm6dsv16x_config *config = dev->config;
	stmdev_ctx_t *ctx = dev->data;
	uint8_t id;
	int ret;

	if (!spi_is_ready_dt(&config->spi)) {
		return -ENODEV;
	}

	*ctx = (stmdev_ctx_t) {
		.read_reg = mf_lsm6dsv16x_spi_read,
		.write_reg = mf_lsm6dsv16x_spi_write,
		.mdelay = mf_lsm6dsv16x_delay,
		.handle = (void *)&config->spi,
	};

	ret = lsm6dsv16x_mem_bank_set(ctx, LSM6DSV16X_MAIN_MEM_BANK);
	if (ret == 0) {
		ret = lsm6dsv16x_device_id_get(ctx, &id);
	}
	if (ret != 0) {
		return ret;
	}
	if (id != LSM6DSV16X_ID) {
		return -ENODEV;
	}

	ret = lsm6dsv16x_sw_reset(ctx);
	if (ret == 0) {
		ret = lsm6dsv16x_auto_increment_set(ctx, 1);
	}
	if (ret == 0) {
		ret = lsm6dsv16x_block_data_update_set(ctx, 1);
	}
	if (ret == 0) {
		ret = lsm6dsv16x_xl_full_scale_set(ctx, config->accel_range);
	}
	if (ret == 0) {
		ret = lsm6dsv16x_gy_full_scale_set(ctx, config->gyro_range);
	}
	if (ret == 0) {
		ret = lsm6dsv16x_xl_data_rate_set(ctx, config->accel_odr);
	}
	if (ret == 0) {
		ret = lsm6dsv16x_gy_data_rate_set(ctx, config->gyro_odr);
	}
	return ret;
}

#define MF_LSM6DSV16X_DEFINE(inst)                                                         \
	static stmdev_ctx_t mf_lsm6dsv16x_data_##inst;                                      \
	static const struct mf_lsm6dsv16x_config mf_lsm6dsv16x_config_##inst = {             \
		.spi = SPI_DT_SPEC_INST_GET(inst, SPI_WORD_SET(8)),                         \
		.accel_range = DT_INST_ENUM_IDX(inst, accel_range),                         \
		.gyro_range = DT_INST_PROP(inst, gyro_range),                               \
		.accel_odr = DT_INST_PROP(inst, accel_odr),                                 \
		.gyro_odr = DT_INST_PROP(inst, gyro_odr),                                   \
		.drdy_pin = DT_INST_PROP(inst, drdy_pin),                                   \
		.drdy_pulsed = DT_INST_PROP(inst, drdy_pulsed),                             \
	};                                                                                 \
	DEVICE_DT_INST_DEFINE(inst, mf_lsm6dsv16x_init, NULL, &mf_lsm6dsv16x_data_##inst,     \
			      &mf_lsm6dsv16x_config_##inst, POST_KERNEL,                    \
			      MF_LSM6DSV16X_INIT_PRIORITY, NULL);

DT_INST_FOREACH_STATUS_OKAY(MF_LSM6DSV16X_DEFINE)
