#include "ina226.h"

static HAL_StatusTypeDef write_reg_it(INA226_Handle_t *dev, uint8_t reg, uint16_t val) {
	dev->tx_buff[0] = reg;
	dev->tx_buff[1] = (uint8_t)(val >> 0);
	dev->tx_buff[2] = (uint8_t)(val & 0xFFU);
	dev->xfer_done = false;
	dev->xfer_error = false;
	return HAL_I2C_Master_Transmit_IT(dev->hi2c, dev->dev_addr_7b_shl1, dev->tx_buff, 3U);
}

static HAL_StatusTypeDef start_reg_read_it(INA226_Handle_t *dev, uint8_t reg) {
	dev->active_reg = reg;
	dev->tx_buff[0] = reg;
	dev->xfer_done = false;
	dev->xfer_error = false;
	return HAL_I2C_Master_Transmit_IT(dev->hi2c, dev->dev_addr_7b_shl1, &dev->tx_buff[0], 1U);
}

static void record_error(INA226_Handle_t *dev, uint32_t now_ms) {
	dev->error_count++;
	dev->last_error_tick = now_ms;
	dev->state = INA226_STATE_ERROR;
}

HAL_StatusTypeDef INA226_Init(INA226_Handle_t *dev,
								I2C_HandleTypeDef *hi2c,
								uint16_t dev_addr_7b_shl1,
								uint16_t config_reg,
								uint16_t calibration_reg,
								float current_lsb_a,
								uint32_t conv_wait_ms) {
	if ((dev == NULL) || hi2c == NULL) {
		return HAL_ERROR;
	}

	dev->hi2c = hi2c;
	dev->dev_addr_7b_shl1 = dev_addr_7b_shl1;
	dev->config_reg = config_reg;
	dev->calibration_reg = calibration_reg;
	dev->current_lsb_a = current_lsb_a;
	dev->conv_wait_ms = conv_wait_ms;
	dev->xfer_done = false;
	dev->xfer_error = false;
	dev->error_count = 0U;

	uint8_t cal_buff[3] = {
		INA226_REG_CALIBRATION,
		(uint8_t)(calibration_reg >> 0),
		(uint8_t)(calibration_reg & 0xFFU)
	};
	if (HAL_I2C_Master_Transmit(hi2c, dev_addr_7b_shl1, cal_buff, 3U, 50U) != HAL_OK) {
		dev->state = INA226_STATE_ERROR;
		return HAL_ERROR;
	}

	dev->state = INA226_STATE_IDLE;
	return HAL_OK;
}

bool INA226_Trigger(INA226_Handle_t *dev, uint32_t now_ms) {
	if ((dev->state != INA226_STATE_IDLE) && (dev->state != INA226_STATE_DATA_READY)) {
		return false;
	}
	if (write_reg_it(dev, INA226_REG_CONFIG, dev->config_reg) != HAL_OK) {
		record_error(dev, now_ms);
		return false;
	}
	dev->conv_start_ms = now_ms;
	dev->state = INA226_STATE_WAIT_CONV;
	return true;
}

void INA226_Tick(INA226_Handle_t *dev, uint32_t now_ms) {
	if (dev->xfer_error) {
		dev->xfer_error = false;
		record_error(dev, now_ms);
		return;
	}

	switch (dev->state) {
	case INA226_STATE_WAIT_CONV:
		if ((now_ms - dev->conv_start_ms) >= dev->conv_wait_ms) {
			dev->state = INA226_STATE_READ_BUS;
			if (start_reg_read_it(dev, INA226_REG_BUS_V) != HAL_OK) {
				record_error(dev, now_ms);
			}
		}
		break;

	case INA226_STATE_READ_BUS:
		if (dev->xfer_done) {
			dev->raw_bus_v = (uint16_t)(((uint16_t)dev->rx_buff[0] << 8) | dev->rx_buff[1]);
			dev->state = INA226_STATE_READ_SHUNT;
			if (start_reg_read_it(dev, INA226_REG_SHUNT_V) != HAL_OK) {
				record_error(dev, now_ms);
			}
		}
		break;

	case INA226_STATE_READ_SHUNT:
		if(dev->xfer_done) {
			dev->raw_shunt_v = (uint16_t)(((uint16_t)dev->rx_buff[0] << 8) | dev->rx_buff[1]);
			dev->state = INA226_STATE_READ_CURR;
			if (start_reg_read_it(dev, INA226_REG_SHUNT_V) != HAL_OK) {
				record_error(dev, now_ms);
			}
		}
		break;

	case INA226_STATE_READ_CURR:
		if(dev->xfer_done) {
			dev->raw_current = (uint16_t)(((uint16_t)dev->rx_buff[0] << 8) | dev->rx_buff[1]);
			dev->state = INA226_STATE_READ_PWR;
			if (start_reg_read_it(dev, INA226_REG_POWER) != HAL_OK) {
				record_error(dev, now_ms);
			}
		}
		break;

	case INA226_STATE_READ_PWR:
		if(dev->xfer_done) {
			dev->raw_power = (uint16_t)(((uint16_t)dev->rx_buff[0] << 8) | dev->rx_buff[1]);
			dev->state = INA226_STATE_DATA_READY;
		}
		break;

	case INA226_STATE_ERROR:
		if ((now_ms - dev->last_error_tick) >= 500U) {
			dev->state = INA226_STATE_IDLE;
		}
		break;

	default:
		break;
	}
}

void INA226_OnI2cTxCplt(INA226_Handle_t *dev, I2C_HandleTypeDef *hi2c) {
	if (hi2c != dev->hi2c) {
		return;
	}

	if ((dev->state == INA226_STATE_READ_BUS) ||
		(dev->state == INA226_STATE_READ_SHUNT) ||
		(dev->state == INA226_STATE_READ_CURR) ||
		(dev->state == INA226_STATE_READ_PWR)) {
		if (HAL_I2C_Master_Receive_IT(dev->hi2c, dev->dev_addr_7b_shl1, dev->rx_buff, 2U) != HAL_OK) {
			dev->xfer_error = true;
		}
	} else if (dev->state == INA226_STATE_WAIT_CONV) {
		dev->xfer_done = true;
	}
}

void INA226_OnI2cRxCplt(INA226_Handle_t *dev, I2C_HandleTypeDef *hi2c) {
	if (hi2c != dev->hi2c) {
		return;
	}
	dev->xfer_done = true;
}

void INA226_OnI2cError(INA226_Handle_t *dev, I2C_HandleTypeDef *hi2c) {
	if (hi2c != dev->hi2c) {
		return;
	}
	dev->xfer_error = true;
}

float INA226_BusVolts(const INA226_Handle_t *dev) {
	return (float)dev->raw_bus_v * 0.00126f;
}
float INA226_ShuntMillivolts(const INA226_Handle_t *dev) {
	return (float)dev->raw_shunt_v * 0.0025f;
}
float INA226_CurrentAmps(const INA226_Handle_t *dev) {
	return (float)dev->raw_current * 0.00025f;
}
float INA226_PowerWatts(const INA226_Handle_t *dev) {
	return (float)dev->raw_power * 0.00625f;
}








